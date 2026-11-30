//! The command line's tests: each file's own, and every command line in command_lines.txt
//! parsed to what that file expects.
const std = @import("std");
const command_line = @import("command_line.zig");

test {
    _ = command_line;
    _ = @import("parse.zig");
    _ = @import("help.zig");
    _ = @import("report.zig");
}

/// Each C options struct as `field=value` lines; a NULL string reads as "", which the C API
/// treats alike.
fn dump(w: *std.Io.Writer, comptime prefix: []const u8, comptime T: type, value: T) std.Io.Writer.Error!void {
    const info = @typeInfo(T).@"struct";
    inline for (info.field_names, info.field_types) |field, Field| {
        const x = @field(value, field);
        const name = prefix ++ field;
        switch (Field) {
            [*c]const u8 => try w.print("{s}={s}\n", .{ name, if (x == null) "" else std.mem.span(x) }),
            [*c]const [*c]const u8 => {
                const count = @field(value, field[0 .. field.len - "filenames".len] ++ "count");
                for (0..count) |k| try w.print("{s}={s}\n", .{ name, std.mem.span(x[k]) });
            },
            usize => {},
            f64, c_ushort, bool => try w.print("{s}={any}\n", .{ name, x }),
            else => try dump(w, name ++ ".", Field, x),
        }
    }
}

/// What a command line parses to, in the fixture's words.
fn describe(arena: std.mem.Allocator, words: []const [:0]const u8) ![]const u8 {
    var out: std.Io.Writer.Allocating = .init(arena);
    const w = &out.writer;
    switch (try command_line.read(arena, words)) {
        inline else => |outcome| switch (outcome) {
            .options => |o| try dump(w, "", @TypeOf(o), o),
            .help => try w.writeAll("help\n"),
            .version => try w.writeAll("version\n"),
            .failure => |f| {
                try w.print("error: {s}\n", .{f.message});
                if (f.hint.len > 0) try w.print("hint: {s}\n", .{f.hint});
            },
        },
    }
    return out.written();
}

test "every command line found in use parses to what command_lines.txt expects" {
    var a: std.heap.ArenaAllocator = .init(std.testing.allocator);
    defer a.deinit();
    const arena = a.allocator();

    var failures: usize = 0;
    var checked: usize = 0;
    var lines = std.mem.splitScalar(u8, @embedFile("command_lines.txt"), '\n');
    var next = lines.next();
    while (next) |line| {
        next = lines.next();
        if (line.len == 0 or line[0] == '#') continue;
        var expected: std.Io.Writer.Allocating = .init(arena);
        while (next) |indented| : (next = lines.next()) {
            if (!std.mem.startsWith(u8, indented, "    ")) break;
            try expected.writer.print("{s}\n", .{indented[4..]});
        }
        var words: std.ArrayList([:0]const u8) = .empty;
        var it = std.mem.tokenizeScalar(u8, line, ' ');
        while (it.next()) |word| try words.append(arena, try arena.dupeSentinel(u8, word, 0));
        try std.testing.expectEqualStrings("xdyn", words.items[0]);
        const actual = try describe(arena, words.items[1..]);
        if (!std.mem.eql(u8, expected.written(), actual)) {
            std.debug.print("\n{s}\n--- expected:\n{s}--- got:\n{s}", .{ line, expected.written(), actual });
            failures += 1;
        }
        checked += 1;
    }
    try std.testing.expect(checked > 0);
    try std.testing.expectEqual(0, failures);
}
