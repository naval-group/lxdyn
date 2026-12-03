//! Two lines on stderr before a command runs: what it runs with, then where its results go or
//! where to connect. One more once `run` is done or a server is stopped.
const std = @import("std");
const c = @import("c_api");
const options = @import("options.zig");
const Tag = std.meta.Tag(@import("command_line.zig").Request);
const Terminal = std.Io.Terminal;
const Allocator = std.mem.Allocator;

const Item = struct {
    label: []const u8 = "",
    value: []const u8,
    style: enum { file, value, note } = .value,
    /// Starts the second line, so the recap needs no width to lay out.
    starts_line: bool = false,
};

/// The settings of the command `tag` names, from its parsed options.
pub fn items(arena: Allocator, comptime tag: Tag, o: anytype) Allocator.Error![]const Item {
    var list: std.ArrayList(Item) = .empty;
    switch (tag) {
        .run => {
            try list.append(arena, try files(arena, o.yaml_filenames, o.yaml_count, "no YAML file"));
            try list.appendSlice(arena, &try integration(arena, o));
            try list.append(arena, .{ .label = "t", .value = try std.fmt.allocPrint(arena, "{d} → {s}", .{ o.tstart, try seconds(arena, o.tend) }) });
            try list.append(arena, .{ .label = "output", .value = try output(arena, o.output), .starts_line = true });
            if (given(o.wave_output)) try list.append(arena, .{ .label = "waves", .value = std.mem.span(o.wave_output) });
        },
        .serve_cs => {
            try list.append(arena, try files(arena, o.server.yaml_filenames, o.server.yaml_count, "no YAML file"));
            try list.appendSlice(arena, &try integration(arena, o));
            try list.appendSlice(arena, &.{ try port(arena, o.server.grpc, o.server.port), stop });
        },
        .serve_me => {
            try list.append(arena, try files(arena, o.server.yaml_filenames, o.server.yaml_count, "no YAML file"));
            try list.appendSlice(arena, &.{ try port(arena, o.server.grpc, o.server.port), stop });
        },
        .serve_waves => {
            try list.append(arena, try files(arena, o.yaml_filenames, o.yaml_count, "built-in sea"));
            try list.appendSlice(arena, &.{ try port(arena, true, o.port), stop });
        },
        .gz => {
            try list.append(arena, try files(arena, o.yaml_filenames, o.yaml_count, "no YAML file"));
            try list.append(arena, .{ .label = "stl", .value = if (given(o.stl_filename)) std.mem.span(o.stl_filename) else "?", .style = .file });
            try list.append(arena, .{ .label = "phi", .value = try std.fmt.allocPrint(arena, "±{d}° by {d}°", .{ o.phi_max, o.dphi }) });
            try list.append(arena, .{ .label = "output", .value = if (given(o.output_csv)) std.mem.span(o.output_csv) else "stdout", .starts_line = true });
        },
        .overview => unreachable,
    }
    return list.items;
}

const stop: Item = .{ .value = "Ctrl-C stops", .style = .note };

fn integration(arena: Allocator, o: anytype) Allocator.Error![2]Item {
    return .{
        .{ .label = "solver", .value = std.mem.span(o.solver) },
        .{ .label = "dt", .value = try seconds(arena, o.dt) },
    };
}

fn given(s: [*c]const u8) bool {
    return s != null and s[0] != 0;
}

fn files(arena: Allocator, names: [*c]const [*c]const u8, count: usize, none: []const u8) Allocator.Error!Item {
    if (count == 0) return .{ .value = none, .style = .file };
    var joined: std.ArrayList(u8) = .empty;
    for (0..count) |k| {
        if (k > 0) try joined.appendSlice(arena, " + ");
        try joined.appendSlice(arena, std.mem.span(names[k]));
    }
    return .{ .value = joined.items, .style = .file };
}

/// Where run's results go: -o adds to the YAML's output section, and a bare format name is stdout.
fn output(arena: Allocator, name: [*c]const u8) Allocator.Error![]const u8 {
    if (!given(name)) return "see YAML section";
    const text = std.mem.span(name);
    for ([_][]const u8{ "csv", "tsv", "json" }) |format_name|
        if (std.mem.eql(u8, text, format_name)) return std.fmt.allocPrint(arena, "stdout ({s}) + YAML section", .{text});
    return std.fmt.allocPrint(arena, "{s} + YAML section", .{text});
}

/// A time not given reads as `?`, and the C++ says which option it needs.
fn seconds(arena: Allocator, s: f64) Allocator.Error![]const u8 {
    return if (std.math.isNan(s)) "? s" else std.fmt.allocPrint(arena, "{d} s", .{s});
}

/// The port alone: a server listens on every interface, so the host is whichever one reaches it.
fn port(arena: Allocator, grpc: bool, number: c_ushort) Allocator.Error!Item {
    return .{
        .label = if (grpc) "grpc port" else "ws port",
        .value = try std.fmt.allocPrint(arena, "{d}", .{number}),
        .starts_line = true,
    };
}

pub fn format(t: Terminal, list: []const Item) Terminal.SetColorError!void {
    const w = t.writer;
    for (list, 0..) |item, k| {
        if (item.starts_line) {
            try w.writeAll("\n  ");
        } else if (k > 0) try dim(t, " · ");
        if (item.label.len > 0) {
            try t.setColor(.dim);
            try w.print("{s}:", .{item.label});
            try t.setColor(.reset);
            try w.writeByte(' ');
        }
        switch (item.style) {
            .file => try styled(t, .bold, item.value),
            .note => try dim(t, item.value),
            .value => try w.writeAll(item.value),
        }
    }
    try w.writeByte('\n');
}

/// `Done in 3.654 s`, after a run that succeeded.
pub fn formatDone(t: Terminal, elapsed: std.Io.Duration) Terminal.SetColorError!void {
    const ms = elapsed.toMilliseconds();
    try styled(t, .green, "Done");
    try t.writer.print(" in {d}.{d:0>3} s", .{ @divTrunc(ms, 1000), @as(u64, @intCast(@rem(ms, 1000))) });
    try t.writer.writeByte('\n');
}

/// After a server stops: on a line of its own, as Ctrl-C leaves the terminal's `^C` on the current one.
pub fn formatStopped(t: Terminal) Terminal.SetColorError!void {
    try t.writer.writeByte('\n');
    try styled(t, .green, "Stopped");
    try t.writer.writeByte('\n');
}

/// Writes on stderr whole, as report.zig does; a stderr that cannot be written leaves nowhere to say so.
pub fn print(io: std.Io, comptime f: anytype, args: anytype) void {
    var buffer: [1024]u8 = undefined;
    const stderr = io.lockStderr(&buffer, null) catch return;
    defer io.unlockStderr();
    @call(.auto, f, .{stderr.terminal()} ++ args) catch return;
    stderr.file_writer.interface.flush() catch return;
}

fn dim(t: Terminal, text: []const u8) Terminal.SetColorError!void {
    try styled(t, .dim, text);
}

fn styled(t: Terminal, color: Terminal.Color, text: []const u8) Terminal.SetColorError!void {
    try t.setColor(color);
    try t.writer.writeAll(text);
    try t.setColor(.reset);
}

const testing = std.testing;
const parse = @import("parse.zig");

fn render(comptime command: anytype, comptime tag: Tag, args: []const [:0]const u8, mode: Terminal.Mode) ![]const u8 {
    var a: std.heap.ArenaAllocator = .init(testing.allocator);
    defer a.deinit();
    const parsed = (try parse.parse(command, a.allocator(), args)).options;
    var out: std.Io.Writer.Allocating = .init(testing.allocator);
    errdefer out.deinit();
    try format(.{ .writer = &out.writer, .mode = mode }, try items(a.allocator(), tag, parsed.values));
    return out.toOwnedSlice();
}

fn contains(haystack: []const u8, needle: []const u8) bool {
    return std.mem.find(u8, haystack, needle) != null;
}

test "off a terminal, the recap carries no escape code" {
    const text = try render(options.run, .run, &.{ "ship.yml", "--tend", "60" }, .no_color);
    defer testing.allocator.free(text);
    try testing.expect(!contains(text, "\x1b"));
}

test "a server says where to connect, by its transport" {
    const ws = try render(options.serve_cs, .serve_cs, &.{ "bluerov.yml", "-p", "9002" }, .no_color);
    defer testing.allocator.free(ws);
    try testing.expect(contains(ws, "ws port: 9002"));
    const grpc = try render(options.serve_me, .serve_me, &.{ "ship.yml", "--grpc" }, .no_color);
    defer testing.allocator.free(grpc);
    try testing.expect(contains(grpc, "grpc port: 50051"));
}

test "where the results go or where to connect starts the second line" {
    const run = try render(options.run, .run, &.{ "ship.yml", "--tend", "60", "-o", "out.h5" }, .no_color);
    defer testing.allocator.free(run);
    try testing.expect(contains(run, "\n  output: out.h5"));
    const server = try render(options.serve_me, .serve_me, &.{"ship.yml"}, .no_color);
    defer testing.allocator.free(server);
    try testing.expect(contains(server, "ship.yml\n  ws port:"));
}

test "the done line gives the milliseconds" {
    var out: std.Io.Writer.Allocating = .init(testing.allocator);
    defer out.deinit();
    const t: Terminal = .{ .writer = &out.writer, .mode = .no_color };
    try formatDone(t, .fromMilliseconds(3054));
    try formatDone(t, .fromMilliseconds(12));
    try testing.expect(contains(out.written(), "3.054 s") and contains(out.written(), "0.012 s"));
}

test "the YAML's output section is always named, as -o only adds to it" {
    var a: std.heap.ArenaAllocator = .init(testing.allocator);
    defer a.deinit();
    for ([_][*c]const u8{ null, "out.csv", "csv" }) |name|
        try testing.expect(contains(try output(a.allocator(), name), "YAML section"));
    try testing.expect(std.mem.startsWith(u8, try output(a.allocator(), "csv"), "stdout"));
}
