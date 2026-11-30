//! Diagnostics on stderr: the text the C++ writes when given no callback, coloured by severity on a terminal.
const std = @import("std");
const c = @import("c_api");
const Terminal = std.Io.Terminal;

pub const Severity = enum(c_uint) {
    info = c.XDYN_INFO,
    warning = c.XDYN_WARNING,
    @"error" = c.XDYN_ERROR,
    _,
};

pub const Diagnostic = struct {
    severity: Severity,
    source: []const u8 = "",
    message: []const u8,
    hint: []const u8 = "",
    location: []const u8 = "",
};

/// The callback's context: one per command, living as long as the command's call.
pub const Context = struct {
    io: std.Io,
    debug: bool,
};

/// An `xdyn_diagnostic_fn`. The C++ calls it under its own lock; stderr's lock keeps it whole beside Zig's writes.
pub fn callback(d: [*c]const c.xdyn_diagnostic, ctx: ?*anyopaque) callconv(.c) void {
    const context: *const Context = @ptrCast(@alignCast(ctx));
    // An internal error's location goes in a bug report; any other's only helps under a debugger.
    const located = d.*.status == c.XDYN_INTERNAL_ERROR or context.debug;
    write(context.io, .{
        .severity = @fromBackingInt(@intCast(d.*.severity)),
        .source = std.mem.span(d.*.source),
        .message = std.mem.span(d.*.message),
        .hint = std.mem.span(d.*.hint),
        .location = if (located) std.mem.span(d.*.location) else "",
    });
}

/// Writes `d` whole on stderr; a stderr that cannot be written leaves nowhere to say so.
pub fn write(io: std.Io, d: Diagnostic) void {
    var buffer: [1024]u8 = undefined;
    const stderr = io.lockStderr(&buffer, null) catch return;
    defer io.unlockStderr();
    format(stderr.terminal(), d) catch return;
    stderr.file_writer.interface.flush() catch return;
}

/// The message's first line in the severity's colour, the hint in cyan, the location dimmed.
pub fn format(t: Terminal, d: Diagnostic) Terminal.SetColorError!void {
    const w = t.writer;
    if (d.severity == .warning) {
        try t.setColor(.yellow);
        try t.setColor(.bold);
        try w.writeAll("Warning:");
        try t.setColor(.reset);
        try w.writeByte(' ');
    }
    const first_end = std.mem.findScalar(u8, d.message, '\n') orelse d.message.len;
    if (d.severity == .@"error") {
        try t.setColor(.red);
        try t.setColor(.bold);
    }
    if (d.source.len > 0) try w.print("{s}: ", .{d.source});
    try w.writeAll(d.message[0..first_end]);
    if (d.severity == .@"error") try t.setColor(.reset);
    try w.print("{s}\n", .{d.message[first_end..]});
    if (d.hint.len > 0) {
        try t.setColor(.cyan);
        try w.writeAll(d.hint);
        try t.setColor(.reset);
        try w.writeByte('\n');
    }
    if (d.location.len > 0) {
        try t.setColor(.dim);
        try w.print("at {s}", .{d.location});
        try t.setColor(.reset);
        try w.writeByte('\n');
    }
}

const testing = std.testing;

fn render(d: Diagnostic, mode: Terminal.Mode) ![]u8 {
    var out: std.Io.Writer.Allocating = .init(testing.allocator);
    errdefer out.deinit();
    try format(.{ .writer = &out.writer, .mode = mode }, d);
    return out.toOwnedSlice();
}

fn contains(haystack: []const u8, needle: []const u8) bool {
    return std.mem.find(u8, haystack, needle) != null;
}

test "off a terminal, a diagnostic keeps every part and no escape code" {
    const text = try render(.{ .severity = .@"error", .source = "wind", .message = "bad key\n  line 3", .hint = "Check it.", .location = "a.cpp:1" }, .no_color);
    defer testing.allocator.free(text);
    for ([_][]const u8{ "wind", "bad key\n  line 3", "Check it.", "a.cpp:1" }) |part|
        try testing.expect(contains(text, part));
    try testing.expect(!contains(text, "\x1b"));
}

test "off a terminal, a warning still reads as one" {
    const warning = try render(.{ .severity = .warning, .message = "no wind model" }, .no_color);
    defer testing.allocator.free(warning);
    const info = try render(.{ .severity = .info, .message = "no wind model" }, .no_color);
    defer testing.allocator.free(info);
    try testing.expect(!std.mem.eql(u8, warning, info));
}

test "an error's first line is red, its hint cyan, the rest plain" {
    const text = try render(.{ .severity = .@"error", .message = "bad key\nmore", .hint = "Check it." }, .escape_codes);
    defer testing.allocator.free(text);
    try testing.expect(std.mem.startsWith(u8, text, "\x1b[31m"));
    try testing.expect(contains(text, "\x1b[0m\nmore\n"));
    try testing.expect(contains(text, "\x1b[36mCheck it."));
}
