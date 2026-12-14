// xdyn's own code: its half of libxdyn, the xdyn executable, and the unit-test runners.
// Sources are globbed, so a new .cpp under xdyn/<module>/ or its unit_tests/ registers itself.
const std = @import("std");
const root = @import("../build.zig");
const proto = @import("../proto/build.zig");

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

// One binary for every command: the command line in Zig, the commands through the C API.
pub fn addExecutable(ctx: *const root.Ctx, libxdyn: *std.Build.Step.Compile) void {
    const b = ctx.b;
    const m = ctx.module(.{});
    m.root_source_file = b.path("xdyn/main.zig");
    m.addImport("c_api", cApi(ctx));
    m.addImport("version", versionHeader(ctx));
    m.linkLibrary(libxdyn);
    ctx.linkDeps(m);
    // UTF-8 as the process code page: the arguments arrive in UTF-8, and the C++ opens files by narrow path.
    const exe = b.addExecutable(.{ .name = "xdyn", .root_module = m, .win32_manifest = b.path("xdyn/xdyn.manifest") });
    exe.step.dependOn(ctx.codegen.step);
    if (!ctx.isWindows()) exe.pie = false; // the closure may be non-PIC; PIE is N/A on COFF
    b.installArtifact(exe);
}

// run_all_tests, with gtest and gmock from the closure: `zig build test`.
// Returns the `test` step, which SSC's suite joins.
pub fn addTests(ctx: *const root.Ctx, libxdyn: *std.Build.Step.Compile) *std.Build.Step {
    const b = ctx.b;
    const m = ctx.module(.{});
    m.addCSourceFiles(.{ .root = b.path("xdyn"), .files = &.{"run_all_tests.cpp"}, .flags = ctx.cpp_flags });
    // Absolute, so a test finds its fixtures wherever the suite is started from; XDYN_TEST_DATA_DIR
    // in the environment overrides it where the suite runs on another machine.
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
    step.dependOn(addCliTests(ctx));
    return step;
}

// run_cli_tests: the command line's tests, Zig alone.
fn addCliTests(ctx: *const root.Ctx) *std.Build.Step {
    const b = ctx.b;
    const m = b.createModule(.{
        .root_source_file = b.path("xdyn/cli/tests.zig"),
        .target = ctx.target,
        .optimize = .ReleaseSafe, // a test reading the wrong union field panics instead of passing
    });
    m.addImport("c_api", cApi(ctx));

    const exe = b.addTest(.{ .name = "run_cli_tests", .root_module = m });
    b.installArtifact(exe);
    return &b.addRunArtifact(exe).step;
}

// xdyn_version.h as a Zig module: the banner reads the stamp the C++ reads.
fn versionHeader(ctx: *const root.Ctx) *std.Build.Module {
    return ctx.b.addTranslateC(.{
        .root_source_file = ctx.codegen.version.path(ctx.b, "xdyn_version.h"),
        .target = ctx.target,
        .optimize = ctx.optimize,
    }).createModule();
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
