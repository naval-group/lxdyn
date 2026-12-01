// The pybind11 extension module: `zig build python`, installed as python/xdyn<EXT_SUFFIX>.
const std = @import("std");
const root = @import("../build.zig");

pub fn add(ctx: *const root.Ctx, libxdyn: *std.Build.Step.Compile) void {
    const b = ctx.b;
    const step = b.step("python", "Build the pybind11 extension module (needs -Dpython and -Dpybind11)");
    const pybind11 = b.option([]const u8, "pybind11", "pybind11's include directory (default: $XDYN_PYBIND11, set by the devShell)") orelse
        b.graph.environ_map.get("XDYN_PYBIND11") orelse {
        step.dependOn(&b.addFail("no pybind11 headers: pass -Dpybind11=<include dir> or set $XDYN_PYBIND11 (`nix develop` does).").step);
        return;
    };
    const env = resolvePython(b) orelse {
        step.dependOn(&b.addFail(
            "no usable interpreter: pass -Dpython=<python> or set $XDYN_PYTHON (`nix develop` does).",
        ).step);
        return;
    };

    const flags = root.concat(b, ctx.cpp_flags, &.{"-fvisibility=hidden"});

    const m = ctx.module(.{ .pic = true });
    m.addSystemIncludePath(.{ .cwd_relative = env.include });
    m.addSystemIncludePath(.{ .cwd_relative = pybind11 });
    m.addCSourceFiles(.{
        .root = b.path("xdyn_wrapper_python/src"),
        .files = root.sourcesIn(b, "xdyn_wrapper_python/src", ".cpp"),
        .flags = flags,
    });
    m.linkLibrary(libxdyn);
    ctx.linkDeps(m);

    const lib = b.addLibrary(.{ .name = "pyxdyn", .root_module = m, .linkage = .dynamic });
    lib.step.dependOn(ctx.codegen.step);
    lib.linker_allow_shlib_undefined = true;

    const install = b.addInstallFileWithDir(lib.getEmittedBin(), .prefix, b.fmt("python/xdyn{s}", .{env.ext_suffix}));
    step.dependOn(&install.step);
}

const PythonEnv = struct {
    include: []const u8,
    ext_suffix: []const u8,
};

fn resolvePython(b: *std.Build) ?PythonEnv {
    const exe = b.option([]const u8, "python", "Interpreter to build the extension module for (default: $XDYN_PYTHON, set by the devShell)") orelse
        b.graph.environ_map.get("XDYN_PYTHON") orelse return null;

    const probe =
        \\import sysconfig
        \\print(sysconfig.get_paths()["include"])
        \\print(sysconfig.get_config_var("EXT_SUFFIX"))
    ;

    var code: u8 = 0;
    const out = b.runAllowFail(&.{ exe, "-c", probe }, &code, .ignore) catch return null;
    if (code != 0) return null;
    var it = std.mem.tokenizeScalar(u8, out, '\n');
    const include = it.next() orelse return null;
    const ext_suffix = it.next() orelse return null;
    return .{
        .include = b.dupe(include),
        .ext_suffix = b.dupe(std.mem.trim(u8, ext_suffix, " \r")),
    };
}
