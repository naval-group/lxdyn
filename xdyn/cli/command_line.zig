//! A command line to the command its first argument names, and that command's options.
const std = @import("std");
const c = @import("c_api");
const options = @import("options.zig");
const parse = @import("parse.zig");

/// One field per table in options.zig, named alike, and the overview of them all.
pub const Request = union(enum) {
    overview,
    run: parse.Outcome(c.xdyn_run_options),
    serve_cs: parse.Outcome(c.xdyn_cs_options),
    serve_me: parse.Outcome(c.xdyn_me_options),
    serve_waves: parse.Outcome(c.xdyn_waves_options),
    gz: parse.Outcome(c.xdyn_gz_options),
};

/// A first argument that names no command starts `run`'s arguments, so `xdyn ship.yml …` runs
/// a simulation and `xdyn run serve-cs` reaches a file of that name. Without a command, the help
/// is the overview; `xdyn run --help` is run's own.
pub fn read(arena: std.mem.Allocator, args: []const [:0]const u8) std.mem.Allocator.Error!Request {
    if (args.len > 0) {
        inline for (comptime std.meta.tags(std.meta.Tag(Request))[1..]) |tag| {
            const command = @field(options, @tagName(tag));
            if (std.mem.eql(u8, args[0], command.name))
                return @unionInit(Request, @tagName(tag), try parse.parse(command, arena, args[1..]));
        }
    }
    const outcome = try parse.parse(options.run, arena, args);
    return if (outcome == .help) .overview else .{ .run = outcome };
}

const testing = std.testing;

test "a subcommand takes the arguments after it" {
    var a: std.heap.ArenaAllocator = .init(testing.allocator);
    defer a.deinit();
    const request = try read(a.allocator(), &.{ "serve-cs", "ship.yml", "--dt", "0.1", "-p", "9002" });
    try testing.expectEqual(9002, request.serve_cs.options.values.server.port);
}

test "without a subcommand, the arguments are run's" {
    var a: std.heap.ArenaAllocator = .init(testing.allocator);
    defer a.deinit();
    const request = try read(a.allocator(), &.{ "ship.yml", "--dt", "0.2" });
    try testing.expectEqual(0.2, request.run.options.values.dt);
}

test "after run, a subcommand's name is a file" {
    var a: std.heap.ArenaAllocator = .init(testing.allocator);
    defer a.deinit();
    const o = (try read(a.allocator(), &.{ "run", "serve-cs" })).run.options.values;
    try testing.expectEqualStrings("serve-cs", std.mem.span(o.yaml_filenames[0]));
}

test "a command alone shows its help, and xdyn alone the overview" {
    var a: std.heap.ArenaAllocator = .init(testing.allocator);
    defer a.deinit();
    const arena = a.allocator();
    try testing.expect(try read(arena, &.{}) == .overview);
    try testing.expect(try read(arena, &.{"--help"}) == .overview);
    try testing.expect((try read(arena, &.{"run"})).run == .help);
    try testing.expect((try read(arena, &.{"gz"})).gz == .help);
}

test "serve-waves alone serves its built-in sea" {
    var a: std.heap.ArenaAllocator = .init(testing.allocator);
    defer a.deinit();
    try testing.expectEqual(0, (try read(a.allocator(), &.{"serve-waves"})).serve_waves.options.values.yaml_count);
}
