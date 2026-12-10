// Options: -Dtarget -Ddeps -Ddeps-host -Deigen -Dboost -Dyaml-cpp -Dgoogletest -Ddebug -Dcommit (`zig build --help` lists all).
// Each component's build lives beside its sources; this file resolves what they share.
const std = @import("std");
const builtin = @import("builtin");
const xdyn = @import("xdyn/build.zig");
const ssc = @import("ssc/build.zig");
const proto = @import("proto/build.zig");
const deps = @import("tools/deps/build.zig");
const python = @import("xdyn_wrapper_python/build.zig");
const fmu = @import("xdyn_wrapper_fmi/build.zig");
const tidy = @import("tools/tidy/build.zig");

// gnu at the 2.28 floor, so a native build links on the oldest glibc still in service.
const native_default: std.Target.Query = if (builtin.os.tag == .linux)
    .{ .abi = .gnu, .glibc_version = .{ .major = 2, .minor = 28, .patch = 0 } }
else
    .{};

pub fn build(b: *std.Build) void {
    // Configuration reads $XDYN_* and runs python: neither is visible to the configure cache.
    b.graph.poisonCache();
    const target = b.standardTargetOptions(.{ .default_target = native_default });
    const codegen = addCodegen(b);
    const optimize: std.builtin.OptimizeMode = .ReleaseFast;
    var ctx: Ctx = .{
        .b = b,
        .target = target,
        .optimize = optimize,
        .deps_root = deps.resolveRoot(b, target, codegen.step),
        .eigen_include = pinnedDir(b, "eigen", "XDYN_EIGEN", "Eigen 3 include directory", codegen.step),
        .boost_root = pinnedDir(b, "boost", "XDYN_BOOST", "Boost release tree, whose boost/ holds the headers", codegen.step),
        .yaml_cpp = addYamlCpp(b, target, optimize, codegen.step),
        .googletest = addGoogletest(b, target, optimize, codegen.step),
        .debug = b.option(bool, "debug", "Build xdyn -O0 -g for gdb (deps stay optimized)") orelse false,
        .codegen = codegen,
    };
    ctx.cpp_flags = xdyn.cppFlags(&ctx);

    // libxdyn: one static archive of SSC, xdyn and the generated code.
    const lib = ctx.module(.{});
    ssc.addSources(&ctx, lib);
    xdyn.addSources(&ctx, lib);
    const libxdyn = b.addLibrary(.{ .name = "xdyn", .root_module = lib, .linkage = .static });
    libxdyn.step.dependOn(ctx.codegen.step);
    b.installArtifact(libxdyn);

    xdyn.addExecutable(&ctx, libxdyn);
    if (b.option(bool, "tests", "Build the unit suites (default: true; the release lanes leave them out)") orelse true)
        ssc.addTests(&ctx, libxdyn, xdyn.addTests(&ctx, libxdyn));
    python.add(&ctx, libxdyn); // opt-in: zig build python
    fmu.add(&ctx, libxdyn); // opt-in: zig build fmu
    tidy.add(&ctx); // last: it lists what every other step compiles
}

// What every component shares: the target, the closure, the codegen and the flag sets.
pub const Ctx = struct {
    b: *std.Build,
    target: std.Build.ResolvedTarget,
    optimize: std.builtin.OptimizeMode,
    deps_root: []const u8,
    eigen_include: []const u8,
    boost_root: []const u8,
    yaml_cpp: Upstream,
    googletest: Upstream,
    debug: bool,
    codegen: Codegen,
    cpp_flags: []const []const u8 = &.{},

    pub fn isWindows(ctx: *const Ctx) bool {
        return ctx.target.result.os.tag == .windows;
    }

    // Appended last, since clang's last -O wins: xdyn at -O0, the closure still optimized.
    pub fn withDebug(ctx: *const Ctx, base: []const []const u8) []const []const u8 {
        if (!ctx.debug) return base;
        return concat(ctx.b, base, &.{ "-O0", "-g", "-fno-omit-frame-pointer" });
    }

    pub const ModuleOptions = struct { pic: ?bool = null, strip: ?bool = null, tests: bool = false };

    // A C++ module for the target, with every include path xdyn's sources expect.
    pub fn module(ctx: *const Ctx, opts: ModuleOptions) *std.Build.Module {
        const b = ctx.b;
        const m = b.createModule(.{
            .target = ctx.target,
            .optimize = ctx.optimize,
            .link_libcpp = true,
            .pic = opts.pic,
            .strip = opts.strip,
        });
        if (ctx.isWindows()) m.addCMacro("YAML_CPP_STATIC_DEFINE", "1");
        // -isystem for everything third-party: its diagnostics are not ours to fix.
        m.addSystemIncludePath(.{ .cwd_relative = ctx.boost_root });
        for (ctx.yaml_cpp.includes) |dir| m.addSystemIncludePath(.{ .cwd_relative = dir });
        if (opts.tests) {
            for (ctx.googletest.includes) |dir| m.addSystemIncludePath(.{ .cwd_relative = dir });
            m.linkLibrary(ctx.googletest.lib);
        }
        m.addSystemIncludePath(.{ .cwd_relative = b.fmt("{s}/install/include", .{ctx.deps_root}) });
        m.addIncludePath(b.path("."));
        m.addIncludePath(ctx.codegen.ssc_umbrellas);
        m.addIncludePath(ctx.codegen.version);
        m.addIncludePath(b.path("external"));
        m.addIncludePath(ctx.codegen.proto_messages);
        m.addIncludePath(ctx.codegen.proto_services);
        m.addSystemIncludePath(b.path("external/thirdparty/eigen3-hdf5"));
        m.addSystemIncludePath(b.path("external/thirdparty"));
        m.addSystemIncludePath(b.path("external/stb"));
        m.addSystemIncludePath(b.path("external/rapidjson"));
        m.addSystemIncludePath(.{ .cwd_relative = ctx.eigen_include });
        return m;
    }

    // The closure's core archive, and on Windows the system libraries gRPC and Boost need.
    pub fn linkDeps(ctx: *const Ctx, m: *std.Build.Module) void {
        m.linkLibrary(ctx.yaml_cpp.lib);
        m.addObjectFile(.{ .cwd_relative = ctx.b.fmt("{s}/libxdyndeps_core.a", .{ctx.deps_root}) });
        if (!ctx.isWindows()) return;
        for ([_][]const u8{ "ws2_32", "mswsock", "crypt32", "bcrypt", "iphlpapi", "dbghelp", "advapi32" }) |lib|
            m.linkSystemLibrary(lib, .{});
    }
};

// =============================================================================
// Codegen: SSC's umbrella headers, the gRPC stubs and the version header
// =============================================================================

pub const Codegen = struct {
    step: *std.Build.Step,
    proto_messages: std.Build.LazyPath,
    proto_services: std.Build.LazyPath,
    ssc_umbrellas: std.Build.LazyPath,
    version: std.Build.LazyPath,
};

fn addCodegen(b: *std.Build) Codegen {
    const step = b.step("gen", "Run the code generators on their own");

    const umbrellas = ssc.addUmbrellas(b);
    step.dependOn(&umbrellas.step);

    const stubs = proto.addStubs(b);
    step.dependOn(stubs.step);

    const version = xdyn.addVersionHeader(b);
    step.dependOn(&version.step);

    return .{
        .step = step,
        .proto_messages = stubs.messages,
        .proto_services = stubs.services,
        .ssc_umbrellas = umbrellas.getDirectory(),
        .version = version.getOutputDir(),
    };
}

// A tree the flake pins, headers or sources: one copy serves every target, and a bump needs no closure.
fn pinnedDir(b: *std.Build, name: []const u8, env: []const u8, what: []const u8, codegen: *std.Build.Step) []const u8 {
    return b.option([]const u8, name, b.fmt("{s} (default: ${s}, set by `nix develop`)", .{ what, env })) orelse
        b.graph.environ_map.get(env) orelse {
        deps.fail(b, codegen, b.fmt("no {s}: enter `nix develop`, or pass -D{s}=<dir>", .{ name, name }));
        return "";
    };
}

// A library compiled from a pinned tree, as a closure would.
pub const Upstream = struct { lib: *std.Build.Step.Compile, includes: []const []const u8 };

// The standard xdyn compiles at, which a C++ library and its users share.
const upstream_flags = [_][]const u8{"-std=gnu++23"};

fn upstreamModule(b: *std.Build, target: std.Build.ResolvedTarget, optimize: std.builtin.OptimizeMode) *std.Build.Module {
    // PIC, since the Python module and the FMU are shared libraries.
    return b.createModule(.{ .target = target, .optimize = optimize, .link_libcpp = true, .pic = true });
}

// Its contrib/ is left out: xdyn uses none of it.
fn addYamlCpp(b: *std.Build, target: std.Build.ResolvedTarget, optimize: std.builtin.OptimizeMode, codegen: *std.Build.Step) Upstream {
    const dir = pinnedDir(b, "yaml-cpp", "XDYN_YAML_CPP", "yaml-cpp source tree", codegen);
    const include = b.pathJoin(&.{ dir, "include" });
    const src = b.pathJoin(&.{ dir, "src" });
    const m = upstreamModule(b, target, optimize);
    m.addIncludePath(.{ .cwd_relative = include });
    if (target.result.os.tag == .windows) m.addCMacro("YAML_CPP_STATIC_DEFINE", "1");
    m.addCSourceFiles(.{ .root = .{ .cwd_relative = src }, .files = upstreamSources(b, src, ".cpp"), .flags = &upstream_flags });
    const includes = b.allocator.dupe([]const u8, &.{include}) catch @panic("OOM");
    return .{ .lib = b.addLibrary(.{ .name = "yaml-cpp", .root_module = m, .linkage = .static }), .includes = includes };
}

// gtest and gmock, each from its one amalgamated source.
fn addGoogletest(b: *std.Build, target: std.Build.ResolvedTarget, optimize: std.builtin.OptimizeMode, codegen: *std.Build.Step) Upstream {
    const dir = pinnedDir(b, "googletest", "XDYN_GOOGLETEST", "googletest source tree", codegen);
    const includes = b.allocator.dupe([]const u8, &.{
        b.pathJoin(&.{ dir, "googletest/include" }),
        b.pathJoin(&.{ dir, "googlemock/include" }),
    }) catch @panic("OOM");
    const m = upstreamModule(b, target, optimize);
    for (includes) |include| m.addIncludePath(.{ .cwd_relative = include });
    // The amalgamated sources include their parts as src/…, from their project's root.
    m.addIncludePath(.{ .cwd_relative = b.pathJoin(&.{ dir, "googletest" }) });
    m.addIncludePath(.{ .cwd_relative = b.pathJoin(&.{ dir, "googlemock" }) });
    m.addCSourceFiles(.{
        .root = .{ .cwd_relative = dir },
        .files = &.{ "googletest/src/gtest-all.cc", "googlemock/src/gmock-all.cc" },
        .flags = &upstream_flags,
    });
    return .{ .lib = b.addLibrary(.{ .name = "gtest", .root_module = m, .linkage = .static }), .includes = includes };
}

// =============================================================================
// Helpers the component files share
// =============================================================================

pub fn fromRoot(b: *std.Build, sub_path: []const u8) []const u8 {
    return b.root.joinString(b.allocator, sub_path) catch @panic("OOM");
}

pub fn concat(b: *std.Build, base: []const []const u8, extra: []const []const u8) []const []const u8 {
    const out = b.allocator.alloc([]const u8, base.len + extra.len) catch @panic("OOM");
    @memcpy(out[0..base.len], base);
    @memcpy(out[base.len..], extra);
    return out;
}

// Every `ext` file directly in `dir`, sorted.
pub fn sourcesIn(b: *std.Build, dir: []const u8, ext: []const u8) []const []const u8 {
    var handle = b.root.openDir(b.graph.io, dir, .{ .iterate = true }) catch
        std.debug.panic("cannot open {s} to collect sources", .{dir});
    defer handle.close(b.graph.io);
    return filesIn(b, handle, dir, ext);
}

// The same for an absolute `dir`, and none while it is unset, so `zig build --help` runs without it.
fn upstreamSources(b: *std.Build, dir: []const u8, ext: []const u8) []const []const u8 {
    if (!std.fs.path.isAbsolute(dir)) return &.{};
    var handle = std.Io.Dir.cwd().openDir(b.graph.io, dir, .{ .iterate = true }) catch
        std.debug.panic("cannot open {s} to collect sources", .{dir});
    defer handle.close(b.graph.io);
    return filesIn(b, handle, dir, ext);
}

fn filesIn(b: *std.Build, handle: std.Io.Dir, dir: []const u8, ext: []const u8) []const []const u8 {
    var found: std.ArrayList([]const u8) = .empty;
    var it = handle.iterate();
    while (it.next(b.graph.io) catch std.debug.panic("cannot read {s}", .{dir})) |entry| {
        if (entry.kind != .file) continue;
        if (!std.mem.endsWith(u8, entry.name, ext)) continue;
        found.append(b.allocator, b.dupe(entry.name)) catch @panic("OOM");
    }
    return sorted(b, &found);
}

pub fn sorted(b: *std.Build, found: *std.ArrayList([]const u8)) []const []const u8 {
    std.mem.sort([]const u8, found.items, {}, struct {
        fn lessThan(_: void, a: []const u8, c: []const u8) bool {
            return std.mem.order(u8, a, c) == .lt;
        }
    }.lessThan);
    return found.toOwnedSlice(b.allocator) catch @panic("OOM");
}
