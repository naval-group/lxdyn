//! xdyn's entry point: the command line is read here, and each command runs through the C API.
const std = @import("std");
const builtin = @import("builtin");
const c = @import("c_api");
const command_line = @import("cli/command_line.zig");
const help = @import("cli/help.zig");
const options = @import("cli/options.zig");
const recap = @import("cli/recap.zig");
const report = @import("cli/report.zig");
const version = @import("version");

/// The help's width off a terminal, and its widest on one: longer lines read worse.
const help_width = 80;
const help_max_width = 100;

pub fn main(init: std.process.Init) !u8 {
    const arena = init.arena.allocator();
    const argv = try init.minimal.args.toSlice(arena);
    const args = argv[1..];
    switch (try command_line.read(arena, args)) {
        .overview => {
            try writeHelp(init, struct {
                fn f(t: std.Io.Terminal, width: usize) !void {
                    try help.overview(t, width);
                }
            }.f);
            return 0;
        },
        inline else => |outcome, tag| switch (outcome) {
            .help => {
                try writeHelp(init, struct {
                    fn f(t: std.Io.Terminal, width: usize) !void {
                        try help.write(@field(options, @tagName(tag)), t, width);
                    }
                }.f);
                return 0;
            },
            .version => {
                var buffer: [1024]u8 = undefined;
                var stdout = std.Io.File.stdout().writer(init.io, &buffer);
                try stdout.interface.print("xdyn {s} ({s})\n\n{s}", .{ version.XDYN_VERSION, version.XDYN_COMMIT, help.copyright });
                try stdout.interface.flush();
                return 0;
            },
            .failure => |failure| {
                report.write(init.io, .{
                    .severity = .@"error",
                    .message = try std.fmt.allocPrint(arena, "The command line is invalid: {s}", .{failure.message}),
                    .hint = failure.hint,
                });
                return 1;
            },
            .options => |parsed| {
                var o = parsed.values;
                if (tag == .run) {
                    // "xdyn" rather than argv[0]'s path, so the record reads alike on every machine.
                    const words = try arena.alloc([]const u8, argv.len);
                    words[0] = "xdyn";
                    for (args, words[1..]) |arg, *word| word.* = arg;
                    o.command_line = try std.mem.joinZ(arena, " ", words);
                }
                if (!parsed.quiet) recap.print(init.io, recap.format, .{try recap.items(arena, tag, o)});
                const start = std.Io.Clock.awake.now(init.io);
                var context: report.Context = .{ .io = init.io, .debug = debug(o) };
                const status = @field(c, "xdyn_" ++ @tagName(tag))(&o, report.callback, &context);
                if (status == c.XDYN_OK and !parsed.quiet) switch (tag) {
                    .run => recap.print(init.io, recap.formatDone, .{start.durationTo(std.Io.Clock.awake.now(init.io))}),
                    .serve_cs, .serve_me, .serve_waves => recap.print(init.io, recap.formatStopped, .{}),
                    else => {},
                };
                return if (status == c.XDYN_OK) 0 else 1;
            },
        },
    }
}

/// A help on stdout, coloured and wrapped to the terminal when stdout is one.
fn writeHelp(init: std.process.Init, comptime body: fn (std.Io.Terminal, usize) anyerror!void) !void {
    const stdout_file = std.Io.File.stdout();
    var buffer: [4096]u8 = undefined;
    var stdout = stdout_file.writer(init.io, &buffer);
    const mode = try std.Io.Terminal.Mode.detect(init.io, stdout_file, given(init, "NO_COLOR"), given(init, "CLICOLOR_FORCE"));
    const width = @min(try columns(init.io, stdout_file) orelse help_width, help_max_width);
    const t: std.Io.Terminal = .{ .writer = &stdout.interface, .mode = mode };
    try help.header(t, version.XDYN_VERSION, version.XDYN_COMMIT);
    try body(t, width);
    try stdout.interface.flush();
}

fn debug(o: anytype) bool {
    const T = @TypeOf(o);
    if (@hasField(T, "debug")) return o.debug;
    if (@hasField(T, "server")) return o.server.debug;
    return false;
}

/// Set and non-empty, as NO_COLOR and CLICOLOR_FORCE are read.
fn given(init: std.process.Init, name: []const u8) bool {
    const value = init.environ_map.get(name) orelse return false;
    return value.len > 0;
}

/// The terminal's width, or null off a terminal.
fn columns(io: std.Io, file: std.Io.File) std.Io.Cancelable!?u16 {
    if (builtin.os.tag == .windows) {
        var info = std.os.windows.CONSOLE.USER_IO.GET_SCREEN_BUFFER_INFO;
        return switch (try info.operate(io, file)) {
            .SUCCESS => @intCast(info.Data.dwWindowSize.X),
            else => null,
        };
    }
    var size: std.posix.winsize = .{ .row = 0, .col = 0, .xpixel = 0, .ypixel = 0 };
    const rc = (try io.operate(.{ .device_io_control = .{
        .file = file,
        .code = std.posix.T.IOCGWINSZ,
        .arg = &size,
    } })).device_io_control;
    return if (rc >= 0 and size.col > 0) size.col else null;
}
