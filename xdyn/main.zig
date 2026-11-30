//! xdyn's entry point: the command line is read here, and each command runs through the C API.
const std = @import("std");
const c = @import("c_api");
const command_line = @import("cli/command_line.zig");
const help = @import("cli/help.zig");
const options = @import("cli/options.zig");
const version = @import("version");

const help_width = 100;

pub fn main(init: std.process.Init) !u8 {
    const arena = init.arena.allocator();
    const argv = try init.minimal.args.toSlice(arena);
    const args = argv[1..];
    switch (try command_line.read(arena, args)) {
        inline else => |outcome, tag| switch (outcome) {
            .help => {
                var buffer: [4096]u8 = undefined;
                var stdout = std.Io.File.stdout().writer(init.io, &buffer);
                try help.banner(&stdout.interface, version.XDYN_VERSION, version.XDYN_COMMIT);
                try help.write(@field(options, @tagName(tag)), &stdout.interface, help_width);
                try stdout.interface.flush();
                return 0;
            },
            .version => {
                var buffer: [256]u8 = undefined;
                var stdout = std.Io.File.stdout().writer(init.io, &buffer);
                try stdout.interface.print("xdyn {s} ({s})\n", .{ version.XDYN_VERSION, version.XDYN_COMMIT });
                try stdout.interface.flush();
                return 0;
            },
            .failure => |failure| {
                var buffer: [1024]u8 = undefined;
                var stderr = std.Io.File.stderr().writer(init.io, &buffer);
                try stderr.interface.print("The command line is invalid: {s}\n", .{failure.message});
                if (failure.hint.len > 0) try stderr.interface.print("{s}\n", .{failure.hint});
                try stderr.interface.flush();
                return 1;
            },
            .options => |parsed| {
                var o = parsed;
                if (tag == .run) {
                    const words = try arena.alloc([]const u8, argv.len);
                    for (argv, words) |arg, *word| word.* = arg;
                    o.command_line = try std.mem.joinZ(arena, " ", words);
                }
                const status = @field(c, "xdyn_" ++ @tagName(tag))(&o, null, null);
                return if (status == c.XDYN_OK) 0 else 1;
            },
        },
    }
}
