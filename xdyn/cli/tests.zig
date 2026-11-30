//! The command line's tests: each file's own, and the parity of every command line found in use
//! between the C++ parsers and the Zig ones.
const std = @import("std");
const c = @import("c_api");
const options = @import("options.zig");
const parse = @import("parse.zig");

test {
    _ = parse;
    _ = @import("help.zig");
}

const Cpp = struct {
    extern fn xdyn_cpp_parse_run(c_int, [*c][*c]u8, *c.xdyn_run_options, [*]u8, usize) c_int;
    extern fn xdyn_cpp_parse_cs(c_int, [*c][*c]u8, *c.xdyn_cs_options, [*]u8, usize) c_int;
    extern fn xdyn_cpp_parse_me(c_int, [*c][*c]u8, *c.xdyn_me_options, [*]u8, usize) c_int;
    extern fn xdyn_cpp_parse_waves(c_int, [*c][*c]u8, *c.xdyn_waves_options, [*]u8, usize) c_int;
    extern fn xdyn_cpp_parse_gz(c_int, [*c][*c]u8, *c.xdyn_gz_options, [*]u8, usize) c_int;
};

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

const Outcome = union(enum) { options: []const u8, help, failure: []const u8 };

fn describe(o: Outcome) []const u8 {
    return switch (o) {
        .options => |dumped| dumped,
        .help => "the help",
        .failure => |message| message,
    };
}

const Mismatch = struct { line: []const u8, cpp: []const u8, zig: []const u8 };

fn compare(
    comptime command: anytype,
    comptime cpp: anytype,
    arena: std.mem.Allocator,
    line: []const u8,
    words: []const [:0]const u8,
) !?Mismatch {
    const Options = @TypeOf(command).Options;

    const argv = try arena.alloc([*c]u8, words.len);
    for (words, argv) |word, *arg| arg.* = @constCast(word.ptr);
    var cpp_options: Options = .{};
    var message: [1024]u8 = @splat(0);
    const cpp_outcome: Outcome = switch (cpp(@intCast(argv.len), argv.ptr, &cpp_options, &message, message.len)) {
        0 => .{ .options = try text(arena, Options, cpp_options) },
        1 => .help,
        else => .{ .failure = try arena.dupe(u8, std.mem.sliceTo(&message, 0)) },
    };

    const zig_outcome: Outcome = switch (try parse.parse(command, arena, words[1..])) {
        .options => |o| .{ .options = try text(arena, Options, o) },
        .help => .help,
        .failure => |f| .{ .failure = f.message },
    };

    const same = std.meta.activeTag(cpp_outcome) == std.meta.activeTag(zig_outcome) and
        (cpp_outcome != .options or std.mem.eql(u8, cpp_outcome.options, zig_outcome.options));
    return if (same) null else .{ .line = line, .cpp = describe(cpp_outcome), .zig = describe(zig_outcome) };
}

fn text(arena: std.mem.Allocator, comptime Options: type, o: Options) ![]const u8 {
    var out: std.Io.Writer.Allocating = .init(arena);
    try dump(&out.writer, "", Options, o);
    return out.written();
}

test "every command line found in use parses alike in C++ and in Zig" {
    var a: std.heap.ArenaAllocator = .init(std.testing.allocator);
    defer a.deinit();
    const arena = a.allocator();

    var mismatches: std.ArrayList(Mismatch) = .empty;
    var compared: usize = 0;
    var lines = std.mem.splitScalar(u8, @embedFile("parity/command_lines.txt"), '\n');
    while (lines.next()) |line| {
        if (line.len == 0 or line[0] == '#') continue;
        var words: std.ArrayList([:0]const u8) = .empty;
        var it = std.mem.tokenizeScalar(u8, line, ' ');
        while (it.next()) |word| try words.append(arena, try arena.dupeSentinel(u8, word, 0));
        const program = words.items[0];
        const mismatch = if (std.mem.eql(u8, program, "xdyn"))
            try compare(options.run, Cpp.xdyn_cpp_parse_run, arena, line, words.items)
        else if (std.mem.eql(u8, program, "xdyn-for-cs"))
            try compare(options.serve_cs, Cpp.xdyn_cpp_parse_cs, arena, line, words.items)
        else if (std.mem.eql(u8, program, "xdyn-for-me"))
            try compare(options.serve_me, Cpp.xdyn_cpp_parse_me, arena, line, words.items)
        else if (std.mem.eql(u8, program, "xdyn-grpc-airy"))
            try compare(options.serve_waves, Cpp.xdyn_cpp_parse_waves, arena, line, words.items)
        else if (std.mem.eql(u8, program, "gz"))
            try compare(options.gz, Cpp.xdyn_cpp_parse_gz, arena, line, words.items)
        else
            std.debug.panic("unknown executable '{s}' in command_lines.txt", .{program});
        if (mismatch) |m| try mismatches.append(arena, m);
        compared += 1;
    }
    for (mismatches.items) |m|
        std.debug.print("\n{s}\n--- C++:\n{s}\n--- Zig:\n{s}\n", .{ m.line, m.cpp, m.zig });
    try std.testing.expect(compared > 0);
    try std.testing.expectEqual(0, mismatches.items.len);
}
