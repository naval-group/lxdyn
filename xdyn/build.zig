// xdyn's own code: its half of libxdyn, the executables, and the unit-test runner.
// Sources are globbed, so a new .cpp under xdyn/<module>/ or its unit_tests/ registers itself.
const std = @import("std");
const root = @import("../build.zig");
const proto = @import("../proto/build.zig");

const Executable = struct {
    name: []const u8,
    source: []const u8,
};

const executables = [_]Executable{
    .{ .name = "xdyn", .source = "xdyn/executables/xdyn.cpp" },
    .{ .name = "gz", .source = "xdyn/executables/gz.cpp" },
    .{ .name = "xdyn-for-cs", .source = "xdyn/executables/xdyn_for_cs.cpp" },
    .{ .name = "xdyn-for-me", .source = "xdyn/executables/xdyn_for_me.cpp" },
    .{ .name = "xdyn-grpc-airy", .source = "xdyn/executables/xdyn_grpc_airy.cpp" },
    .{ .name = "test_orbital_velocities", .source = "xdyn/executables/test_orbital_velocities_and_dynamic_pressures.cpp" },
    .{ .name = "convert_quaternion_to_euler", .source = "xdyn/executables/convert_quaternion_to_euler.cpp" },
};

// Warnings the tree already satisfies, kept satisfied by -Werror: a warning nobody promotes is one nobody sees.
pub const warning_flags = [_][]const u8{
    "-Wcast-align",           "-Wcast-qual",
    "-Wcomma",                "-Wctad-maybe-unsupported",
    "-Wduplicate-enum",       "-Wembedded-directive",
    "-Wextra-semi",           "-Wfour-char-constants",
    "-Wimplicit-fallthrough", "-Winvalid-noreturn",
    "-Wkeyword-macro",        "-Wloop-analysis",
    "-Wmissing-prototypes",   "-Wmissing-variable-declarations",
    "-Wnon-virtual-dtor",     "-Wover-aligned",
    "-Woverloaded-virtual",   "-Wpedantic",
    "-Wpessimizing-move",     "-Wpointer-arith",
    "-Wrange-loop-analysis",  "-Wredundant-decls",
    "-Wself-assign",          "-Wshift-sign-overflow",
    "-Wsigned-enum-bitfield", "-Wstring-conversion",
    "-Wtautological-compare", "-Wthread-safety",
    "-Wundef",                "-Wunused-member-function",
    "-Wunused-template",      "-Wused-but-marked-unused",
    "-Wvla",                  "-Wwrite-strings",
    "-Wformat=2",
};

// The hand-written C++ flag set, shared by every component.
pub fn cppFlags(ctx: *const root.Ctx) []const []const u8 {
    return root.concat(ctx.b, ctx.withDebug(&.{ "-std=gnu++17", "-Wall", "-Wextra", "-Werror", "-fPIC" }), &warning_flags);
}

pub fn addSources(ctx: *const root.Ctx, lib: *std.Build.Module) void {
    const b = ctx.b;
    const cpp = ctx.cpp_flags;

    // xdyn/<module>/*.cpp: depth 2 leaves xdyn/*/unit_tests/ to the test runner.
    lib.addCSourceFiles(.{ .root = b.path("xdyn"), .files = moduleSources(b), .flags = cpp });
    proto.addSources(ctx, lib, &.{ "wave_types", "wave_grpc", "force", "controller", "cosimulation", "model_exchange" });
}

// XDYN_VERSION and XDYN_COMMIT, in the build cache: only the files that include it recompile.
pub fn addVersionHeader(b: *std.Build) *std.Build.Step.ConfigHeader {
    return b.addConfigHeader(.{ .include_path = "xdyn_version.h" }, .{
        .XDYN_VERSION = release(),
        .XDYN_COMMIT = b.option([]const u8, "commit", "Commit stamped into the binaries (default: dev; the flake passes its own)") orelse "dev",
    });
}

// build.zig.zon's version as releases are named: 26.11.0 is 26.11, 26.11.1 stays.
fn release() []const u8 {
    const version = @import("../build.zig.zon").version;
    return comptime if (std.mem.endsWith(u8, version, ".0") and std.mem.count(u8, version, ".") == 2)
        version[0 .. version.len - 2]
    else
        version;
}

pub fn addExecutables(ctx: *const root.Ctx, libxdyn: *std.Build.Step.Compile) void {
    const b = ctx.b;
    for (executables) |spec| {
        const m = ctx.module(.{});
        m.addCSourceFiles(.{ .root = b.path("."), .files = &.{spec.source}, .flags = ctx.cpp_flags });
        m.linkLibrary(libxdyn);
        ctx.linkDeps(m);
        const exe = b.addExecutable(.{ .name = spec.name, .root_module = m });
        exe.step.dependOn(ctx.codegen.step);
        if (!ctx.isWindows()) exe.pie = false; // the closure may be non-PIC; PIE is N/A on COFF
        b.installArtifact(exe);
    }
}

// run_all_tests, with gtest and gmock from the closure: `zig build test`.
// Returns the `test` step, which SSC's suite joins.
pub fn addTests(ctx: *const root.Ctx, libxdyn: *std.Build.Step.Compile) *std.Build.Step {
    const b = ctx.b;
    const m = ctx.module(.{});
    m.addCSourceFiles(.{ .root = b.path("xdyn/executables"), .files = &.{"run_all_tests.cpp"}, .flags = ctx.cpp_flags });
    // Absolute, so a test finds its fixtures wherever the suite is started from.
    const test_data = b.fmt("-DXDYN_TEST_DATA_DIR=\"{s}\"", .{root.fromRoot(b, "test_data")});
    m.addCSourceFiles(.{ .root = b.path("xdyn"), .files = unitTestSources(b), .flags = root.concat(b, ctx.cpp_flags, &.{test_data}) });
    m.linkLibrary(libxdyn);
    m.addObjectFile(.{ .cwd_relative = b.fmt("{s}/libxdyndeps_test.a", .{ctx.deps_root}) });
    ctx.linkDeps(m);

    const exe = b.addExecutable(.{ .name = "run_all_tests", .root_module = m });
    exe.step.dependOn(ctx.codegen.step);
    if (!ctx.isWindows()) exe.pie = false;
    b.installArtifact(exe);

    const run = b.addRunArtifact(exe);
    const scratch = b.addWriteFiles();
    _ = scratch.add(".keep", "");
    run.setCwd(scratch.getDirectory());
    run.addPassthruArgs();
    const step = b.step("test", "Run all unit tests");
    step.dependOn(&run.step);
    step.dependOn(addCliTests(ctx, libxdyn));
    return step;
}

// run_cli_tests: the Zig command line's tests, and its parity with the C++ parsers it replaces.
fn addCliTests(ctx: *const root.Ctx, libxdyn: *std.Build.Step.Compile) *std.Build.Step {
    const b = ctx.b;
    const m = ctx.module(.{});
    m.root_source_file = b.path("xdyn/cli/tests.zig");
    m.optimize = .ReleaseSafe; // a test reading the wrong union field panics instead of passing
    m.addImport("c_api", cApi(ctx));
    m.addCSourceFile(.{ .file = b.path("xdyn/cli/parity/cpp_parsers.cpp"), .flags = ctx.cpp_flags });
    m.linkLibrary(libxdyn);
    ctx.linkDeps(m);

    const exe = b.addTest(.{ .name = "run_cli_tests", .root_module = m });
    exe.step.dependOn(ctx.codegen.step);
    if (!ctx.isWindows()) exe.pie = false;
    b.installArtifact(exe);
    return &b.addRunArtifact(exe).step;
}

// xdyn.h as a Zig module: the one definition of the options both languages read.
fn cApi(ctx: *const root.Ctx) *std.Build.Module {
    return ctx.b.addTranslateC(.{
        .root_source_file = ctx.b.path("xdyn/c_api/xdyn.h"),
        .target = ctx.target,
        .optimize = ctx.optimize,
    }).createModule();
}

fn moduleDirs(b: *std.Build) []const []const u8 {
    var dir = b.root.openDir(b.graph.io, "xdyn", .{ .iterate = true }) catch @panic("cannot open xdyn/");
    defer dir.close(b.graph.io);

    var found: std.ArrayList([]const u8) = .empty;
    var it = dir.iterate();
    while (it.next(b.graph.io) catch @panic("cannot read xdyn/")) |entry| {
        if (entry.kind != .directory) continue;
        found.append(b.allocator, b.dupe(entry.name)) catch @panic("OOM");
    }
    return root.sorted(b, &found);
}

fn moduleSources(b: *std.Build) []const []const u8 {
    var found: std.ArrayList([]const u8) = .empty;
    for (moduleDirs(b)) |dir| {
        if (std.mem.eql(u8, dir, "executables")) continue;
        for (root.sourcesIn(b, b.pathJoin(&.{ "xdyn", dir }), ".cpp")) |name|
            found.append(b.allocator, b.pathJoin(&.{ dir, name })) catch @panic("OOM");
    }
    return root.sorted(b, &found);
}

fn unitTestSources(b: *std.Build) []const []const u8 {
    var dir = b.root.openDir(b.graph.io, "xdyn", .{ .iterate = true }) catch @panic("cannot open xdyn/");
    defer dir.close(b.graph.io);

    var found: std.ArrayList([]const u8) = .empty;
    var walker = dir.walk(b.allocator) catch @panic("OOM");
    defer walker.deinit();
    while (walker.next(b.graph.io) catch @panic("cannot walk xdyn/")) |entry| {
        if (entry.kind != .file) continue;
        if (entry.depth() != 3) continue;
        if (!std.mem.endsWith(u8, entry.basename, ".cpp")) continue;
        if (std.mem.indexOf(u8, entry.path, "unit_tests") == null) continue;
        found.append(b.allocator, b.dupe(entry.path)) catch @panic("OOM");
    }
    return root.sorted(b, &found);
}
