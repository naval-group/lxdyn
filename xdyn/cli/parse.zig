//! Arguments to a command's C options. Only the syntax is checked here: which solvers exist, the
//! time range and the port rule are the C++ `validate()`'s, so every caller gets them.
const std = @import("std");
const options = @import("options.zig");
const Option = options.Option;

pub const Failure = struct {
    message: []const u8,
    hint: []const u8 = "",
};

pub fn Parsed(comptime Options: type) type {
    return struct {
        values: Options,
        quiet: bool = false,
    };
}

pub fn Outcome(comptime Options: type) type {
    return union(enum) { options: Parsed(Options), help, version, failure: Failure };
}

/// The options borrow the strings in `args`; everything else is allocated from `arena`.
pub fn parse(
    comptime command: anytype,
    arena: std.mem.Allocator,
    args: []const [:0]const u8,
) std.mem.Allocator.Error!Outcome(@TypeOf(command).Options) {
    const Options = @TypeOf(command).Options;
    const all = command.options;
    comptime checkCommonOptions(all);
    var out: Options = command.init;
    inline for (all) |option|
        if (option.default) |value| {
            _ = try set(option, &out, value, arena);
        };
    // A command that needs nothing, such as serve-waves on its built-in sea, runs bare.
    if (args.len == 0 and !command.files.optional) return .help;

    var files: std.ArrayList([*c]const u8) = .empty;
    var seen: [all.len]bool = @splat(false);
    var help = false;
    var version = false;
    var quiet = false;
    var only_files = false;
    var i: usize = 0;
    while (i < args.len) : (i += 1) {
        const arg = args[i];
        if (only_files or arg.len < 2 or arg[0] != '-') {
            try files.append(arena, arg.ptr);
        } else if (std.mem.eql(u8, arg, "--")) {
            only_files = true;
        } else if (arg[1] == '-') {
            const body = arg[2..];
            const equals = std.mem.findScalar(u8, body, '=');
            const name = body[0 .. equals orelse body.len];
            if (std.meta.stringToEnum(enum { help, version, quiet }, name)) |common| {
                if (equals != null)
                    return .{ .failure = try fail(arena, "option '--{s}' takes no value.", .{name}) };
                switch (common) {
                    .help => help = true,
                    .version => version = true,
                    .quiet => quiet = true,
                }
                continue;
            }
            const index = findLong(all, name) orelse
                return .{ .failure = try unknown(command, arena, name) };
            var value: ?[:0]const u8 = null;
            if (equals) |e| {
                value = arg[2 + e + 1 ..];
            } else if (kindOf(all, index) != .flag) {
                i += 1;
                if (i == args.len)
                    return .{ .failure = try fail(arena, "option '--{s}' needs a value.", .{name}) };
                value = args[i];
            }
            if (try apply(all, &out, &seen, index, value, arena)) |f| return .{ .failure = f };
        } else {
            var j: usize = 1;
            while (j < arg.len) : (j += 1) {
                if (arg[j] == options.help.short.?) {
                    help = true;
                    continue;
                }
                if (arg[j] == options.quiet.short.?) {
                    quiet = true;
                    continue;
                }
                const index = findShort(all, arg[j]) orelse
                    return .{ .failure = try fail(arena, "unknown option '-{c}'.", .{arg[j]}) };
                var value: ?[:0]const u8 = null;
                if (kindOf(all, index) != .flag) {
                    if (j + 1 < arg.len) {
                        value = arg[j + 1 ..];
                    } else {
                        i += 1;
                        if (i == args.len)
                            return .{ .failure = try fail(arena, "option '-{c}' needs a value.", .{arg[j]}) };
                        value = args[i];
                    }
                }
                if (try apply(all, &out, &seen, index, value, arena)) |f| return .{ .failure = f };
                if (value != null) break;
            }
        }
    }
    if (help) return .help;
    if (version) return .version;
    fieldPtr(command.files.field ++ "_filenames", &out).* = if (files.items.len == 0) null else files.items.ptr;
    fieldPtr(command.files.field ++ "_count", &out).* = files.items.len;
    if (command.resolve) |resolve| resolve(&out);
    return .{ .options = .{ .values = out, .quiet = quiet } };
}

fn apply(
    comptime all: []const Option,
    out: anytype,
    seen: []bool,
    index: usize,
    value: ?[:0]const u8,
    arena: std.mem.Allocator,
) std.mem.Allocator.Error!?Failure {
    inline for (all, 0..) |option, k| if (k == index) {
        if (option.kind == .flag and value != null)
            return try fail(arena, "option '--{s}' takes no value.", .{option.long});
        if (seen[k])
            return try fail(arena, "option '--{s}' is given more than once.", .{option.long});
        seen[k] = true;
        return set(option, out, value orelse "", arena);
    };
    unreachable;
}

fn set(comptime option: Option, out: anytype, value: [:0]const u8, arena: std.mem.Allocator) std.mem.Allocator.Error!?Failure {
    const field = fieldPtr(option.field, out);
    switch (option.kind) {
        .flag => field.* = true,
        .string => field.* = value.ptr,
        .number => field.* = std.fmt.parseFloat(f64, value) catch
            return try fail(arena, "'{s}' is not a number, for '--{s}'.", .{ value, option.long }),
        .port => {
            const port = std.fmt.parseInt(u16, value, 10) catch 0;
            if (port == 0)
                return try fail(arena, "'{s}' is not a port, for '--{s}': it takes a whole number from 1 to 65535.", .{ value, option.long });
            field.* = port;
        },
    }
    return null;
}

/// The parser reads --help, --version and --quiet before the table, so a table option sharing a name would be unreachable.
fn checkCommonOptions(comptime all: []const Option) void {
    for (all) |option| for ([_]Option{ options.help, options.version, options.quiet }) |common| {
        const same_short = if (common.short) |s| option.short == s else false;
        if (std.mem.eql(u8, option.long, common.long) or same_short)
            @compileError("--" ++ option.long ++ " clashes with --" ++ common.long ++ ", which every command takes");
    };
}

fn fail(arena: std.mem.Allocator, comptime format: []const u8, args: anytype) std.mem.Allocator.Error!Failure {
    return .{ .message = try std.fmt.allocPrint(arena, format, args) };
}

fn unknown(comptime command: anytype, arena: std.mem.Allocator, name: []const u8) std.mem.Allocator.Error!Failure {
    const message = try std.fmt.allocPrint(arena, "unknown option '--{s}'.", .{name});
    const hint = if (closest(command.options, name)) |match|
        try std.fmt.allocPrint(arena, "Did you mean '--{s}'?", .{match})
    else
        try std.fmt.allocPrint(arena, "'xdyn {s} --help' lists the options.", .{command.name});
    return .{ .message = message, .hint = hint };
}

/// The only option `name` begins, or the one a typo or two away from it.
fn closest(comptime all: []const Option, name: []const u8) ?[]const u8 {
    var prefix_of: ?[]const u8 = null;
    var prefixes: usize = 0;
    var best: ?[]const u8 = null;
    var best_distance: usize = @max(2, name.len / 3) + 1;
    inline for (all) |option| {
        if (name.len > 0 and std.mem.startsWith(u8, option.long, name)) {
            prefix_of = option.long;
            prefixes += 1;
        }
        const d = distance(name, option.long);
        if (d < best_distance) {
            best = option.long;
            best_distance = d;
        }
    }
    return if (prefixes == 1) prefix_of else best;
}

/// Levenshtein, for option names: both are short, so one row of 64 is enough.
fn distance(a: []const u8, b: []const u8) usize {
    if (a.len >= 64 or b.len >= 64) return std.math.maxInt(usize);
    var row: [64]usize = undefined;
    for (0..b.len + 1) |j| row[j] = j;
    for (a, 1..) |ca, i| {
        var diagonal = row[0];
        row[0] = i;
        for (b, 1..) |cb, j| {
            const above = row[j];
            row[j] = @min(@min(row[j] + 1, row[j - 1] + 1), diagonal + @intFromBool(ca != cb));
            diagonal = above;
        }
    }
    return row[b.len];
}

fn findLong(comptime all: []const Option, name: []const u8) ?usize {
    inline for (all, 0..) |option, k| if (std.mem.eql(u8, option.long, name)) return k;
    return null;
}

fn findShort(comptime all: []const Option, short: u8) ?usize {
    inline for (all, 0..) |option, k| if (option.short == short) return k;
    return null;
}

fn kindOf(comptime all: []const Option, index: usize) options.Kind {
    inline for (all, 0..) |option, k| if (k == index) return option.kind;
    unreachable;
}

fn FieldType(comptime T: type, comptime path: []const u8) type {
    const dot = std.mem.findScalar(u8, path, '.') orelse return @FieldType(T, path);
    return FieldType(@FieldType(T, path[0..dot]), path[dot + 1 ..]);
}

fn fieldPtr(comptime path: []const u8, out: anytype) *FieldType(@TypeOf(out.*), path) {
    if (comptime std.mem.findScalar(u8, path, '.')) |dot|
        return fieldPtr(path[dot + 1 ..], &@field(out.*, path[0..dot]));
    return &@field(out.*, path);
}

const testing = std.testing;

fn parseRun(arena: std.mem.Allocator, args: []const [:0]const u8) !Outcome(@TypeOf(options.run).Options) {
    return parse(options.run, arena, args);
}

fn arenaFor(test_arena: *std.heap.ArenaAllocator) std.mem.Allocator {
    test_arena.* = .init(testing.allocator);
    return test_arena.allocator();
}

test "a bare argument is a YAML file, and the defaults stand" {
    var a: std.heap.ArenaAllocator = undefined;
    defer a.deinit();
    const outcome = try parseRun(arenaFor(&a), &.{ "ship.yml", "--tend", "1" });
    const o = outcome.options.values;
    try testing.expectEqual(1, o.yaml_count);
    try testing.expectEqualStrings("ship.yml", std.mem.span(o.yaml_filenames[0]));
    try testing.expectEqualStrings("rk4", std.mem.span(o.solver));
    try testing.expectEqual(0.1, o.dt);
    try testing.expectEqual(0, o.tstart);
    try testing.expectEqual(1, o.tend);
}

test "-q, alone or grouped, silences the recap" {
    var a: std.heap.ArenaAllocator = undefined;
    defer a.deinit();
    const arena = arenaFor(&a);
    try testing.expect((try parseRun(arena, &.{ "ship.yml", "--tend", "1", "-q" })).options.quiet);
    try testing.expect((try parse(options.serve_cs, arena, &.{ "ship.yml", "-qg" })).options.quiet);
    try testing.expect(!(try parseRun(arena, &.{ "ship.yml", "--tend", "1" })).options.quiet);
}

test "a server's port defaults by transport" {
    var a: std.heap.ArenaAllocator = undefined;
    defer a.deinit();
    const arena = arenaFor(&a);
    try testing.expectEqual(options.websocket_port, (try parse(options.serve_cs, arena, &.{"ship.yml"})).options.values.server.port);
    try testing.expectEqual(options.grpc_port, (try parse(options.serve_me, arena, &.{ "ship.yml", "--grpc" })).options.values.server.port);
    try testing.expectEqual(9003, (try parse(options.serve_cs, arena, &.{ "ship.yml", "-g", "-p", "9003" })).options.values.server.port);
}

test "--tend stays NaN until given" {
    var a: std.heap.ArenaAllocator = undefined;
    defer a.deinit();
    const outcome = try parseRun(arenaFor(&a), &.{"ship.yml"});
    try testing.expect(std.math.isNan(outcome.options.values.tend));
}

test "a value can follow '=', or be glued to its short option" {
    var a: std.heap.ArenaAllocator = undefined;
    defer a.deinit();
    const o = (try parseRun(arenaFor(&a), &.{ "--dt=0.5", "-srkck", "-oout.csv", "ship.yml" })).options.values;
    try testing.expectEqual(0.5, o.dt);
    try testing.expectEqualStrings("rkck", std.mem.span(o.solver));
    try testing.expectEqualStrings("out.csv", std.mem.span(o.output));
}

test "short flags group, and the last may take a value" {
    var a: std.heap.ArenaAllocator = undefined;
    defer a.deinit();
    const o = (try parse(options.serve_cs, arenaFor(&a), &.{ "-vgdp", "9002", "ship.yml" })).options.values;
    try testing.expect(o.server.verbose and o.server.grpc and o.server.debug);
    try testing.expectEqual(9002, o.server.port);
}

test "a negative number is a value, not an option" {
    var a: std.heap.ArenaAllocator = undefined;
    defer a.deinit();
    const o = (try parseRun(arenaFor(&a), &.{ "ship.yml", "--tend", "-5.0", "--tstart", "-10" })).options.values;
    try testing.expectEqual(-5.0, o.tend);
    try testing.expectEqual(-10, o.tstart);
}

test "YAML files keep their order among the options, and '--' ends the options" {
    var a: std.heap.ArenaAllocator = undefined;
    defer a.deinit();
    const o = (try parseRun(arenaFor(&a), &.{ "a.yml", "--tend", "1", "b.yml", "c.yml", "--", "-d.yml" })).options.values;
    try testing.expectEqual(4, o.yaml_count);
    for ([_][]const u8{ "a.yml", "b.yml", "c.yml", "-d.yml" }, 0..) |name, k|
        try testing.expectEqualStrings(name, std.mem.span(o.yaml_filenames[k]));
}

test "-h or --help anywhere asks for the help" {
    var a: std.heap.ArenaAllocator = undefined;
    defer a.deinit();
    const arena = arenaFor(&a);
    try testing.expect(try parseRun(arena, &.{ "ship.yml", "-h" }) == .help);
    try testing.expect(try parse(options.gz, arena, &.{"--help"}) == .help);
}

test "--version asks for the version, whatever else is on the line" {
    var a: std.heap.ArenaAllocator = undefined;
    defer a.deinit();
    const arena = arenaFor(&a);
    try testing.expect(try parseRun(arena, &.{"--version"}) == .version);
    try testing.expect(try parseRun(arena, &.{ "ship.yml", "--dt", "0.1", "--version" }) == .version);
    try testing.expect(try parse(options.serve_cs, arena, &.{"--version"}) == .version);
}

fn contains(haystack: []const u8, needle: []const u8) bool {
    return std.mem.find(u8, haystack, needle) != null;
}

test "an unknown option suggests the one it begins, or the one a typo away" {
    var a: std.heap.ArenaAllocator = undefined;
    defer a.deinit();
    const arena = arenaFor(&a);
    try testing.expect(contains((try parseRun(arena, &.{ "ship.yml", "--te", "1" })).failure.hint, "--tend"));
    try testing.expect(contains((try parseRun(arena, &.{ "ship.yml", "--slover", "rk4" })).failure.hint, "--solver"));
}

test "an option far from any points at the command's help" {
    var a: std.heap.ArenaAllocator = undefined;
    defer a.deinit();
    const f = (try parse(options.serve_me, arenaFor(&a), &.{ "ship.yml", "--no-such-flag" })).failure;
    try testing.expect(contains(f.hint, "serve-me --help"));
}

test "a malformed argument fails, naming its option" {
    var a: std.heap.ArenaAllocator = undefined;
    defer a.deinit();
    const arena = arenaFor(&a);
    const cases = [_]struct { args: []const [:0]const u8, option: []const u8 }{
        .{ .args = &.{ "ship.yml", "--dt" }, .option = "--dt" },
        .{ .args = &.{ "ship.yml", "-s" }, .option = "-s" },
        .{ .args = &.{ "ship.yml", "--dt", "fast" }, .option = "--dt" },
        .{ .args = &.{ "ship.yml", "--dt", "1", "--dt", "2" }, .option = "--dt" },
        .{ .args = &.{ "ship.yml", "-c", "commands.yml" }, .option = "-c" },
        .{ .args = &.{ "ship.yml", "--debug=yes" }, .option = "--debug" },
        .{ .args = &.{ "ship.yml", "--quiet=yes" }, .option = "--quiet" },
    };
    for (cases) |case|
        try testing.expect(contains((try parseRun(arena, case.args)).failure.message, case.option));
    for ([_][:0]const u8{ "70000", "0" }) |port|
        try testing.expect(contains((try parse(options.serve_cs, arena, &.{ "ship.yml", "-p", port })).failure.message, "--port"));
}
