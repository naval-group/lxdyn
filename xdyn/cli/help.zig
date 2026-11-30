//! A command's help, generated from its table and wrapped to the terminal.
const std = @import("std");
const options = @import("options.zig");
const Option = options.Option;
const Writer = std.Io.Writer;
const Terminal = std.Io.Terminal;

const indent = 2;
/// Where descriptions start; a longer option name puts its description on the next line.
const description_column = 30;

/// Headings in bold and option names in cyan, when `t` takes colour.
pub fn write(comptime command: anytype, t: Terminal, terminal_width: usize) Terminal.SetColorError!void {
    const w = t.writer;
    const width = @max(terminal_width, description_column + 30);
    const run = comptime std.mem.eql(u8, command.name, "run");
    try bold(t, "Usage:");
    try w.print(" xdyn {s} [options] <yaml file>...\n\n", .{if (run) "[run]" else command.name});
    try paragraph(w, command.summary, 0, 0, width);
    const all = command.options ++ [_]Option{ options.help, options.version };
    inline for (comptime std.meta.tags(options.Group)) |group| {
        if (comptime inGroup(all, group)) {
            try w.writeByte('\n');
            try bold(t, comptime heading(group) ++ ":");
            try w.writeByte('\n');
            inline for (all) |option| if (option.group == group) try entry(option, t, width);
        }
    }
    if (run) {
        try w.writeByte('\n');
        try bold(t, "Commands:");
        try w.writeByte('\n');
        inline for (options.commands) |other| {
            try w.splatByteAll(' ', indent);
            try coloured(t, .cyan, other.name);
            try w.splatByteAll(' ', description_column - indent - other.name.len);
            try paragraph(w, other.summary, description_column, description_column, width);
        }
        try paragraph(w, "\nA command line without a command runs a simulation. 'xdyn <command> --help' lists a command's options.", 0, 0, width);
    }
}

/// Above every help: what xdyn is, whose it is, and which build this is.
pub fn banner(w: *Writer, version: []const u8, commit: []const u8) Writer.Error!void {
    try w.print(
        \\xdyn, a ship simulator created during the project 'Bassin Numerique (IRT Jules Verne)'.
        \\(c) 2014-2015, IRT Jules Verne (https://www.irt-jules-verne.fr/),
        \\               SIREHNA (https://www.sirehna.com/),
        \\               Naval Group (https://www.naval-group.com/en/),
        \\               Bureau Veritas (https://www.bureauveritas.fr/),
        \\               Hydrocean (https://marine-offshore.bureauveritas.com/bvsolutions),
        \\               STX France (https://chantiers-atlantique.com/en/),
        \\               LHEEA (https://lheea.ec-nantes.fr/)
        \\for the initial version.
        \\(c) 2015-2022 SIREHNA & Naval Group for all subsequent versions.
        \\
        \\Version: {s} ({s})
        \\
        \\
    , .{ version, commit });
}

fn entry(comptime option: Option, t: Terminal, width: usize) Terminal.SetColorError!void {
    const w = t.writer;
    const name = comptime label(option);
    try w.splatByteAll(' ', indent);
    try coloured(t, .cyan, name);
    var column = indent + name.len;
    if (column + 2 > description_column) {
        try w.writeByte('\n');
        column = 0;
    }
    try w.splatByteAll(' ', description_column - column);
    const default = if (option.default) |d| comptime std.fmt.comptimePrint(" Default: {s}.", .{d}) else "";
    try paragraph(w, option.help ++ default, description_column, description_column, width);
}

/// `-s, --solver <name>`, aligned whether or not there is a short form.
fn label(comptime option: Option) []const u8 {
    const short = if (option.short) |s| std.fmt.comptimePrint("-{c}, ", .{s}) else "    ";
    const value = option.value orelse switch (option.kind) {
        .flag => return short ++ "--" ++ option.long,
        .string => "value",
        .number => "number",
        .port => "port",
        .files => "file",
    };
    return short ++ "--" ++ option.long ++ " <" ++ value ++ ">";
}

/// `text` wrapped at `width`, the cursor at `column`, continuation lines indented to `hanging`.
fn paragraph(w: *Writer, text: []const u8, column: usize, hanging: usize, width: usize) Writer.Error!void {
    var at = column;
    var first = true;
    var lines = std.mem.splitScalar(u8, text, '\n');
    while (lines.next()) |line| {
        if (!first) {
            try w.writeByte('\n');
            at = 0;
        }
        var words = std.mem.tokenizeScalar(u8, line, ' ');
        var line_start = true;
        while (words.next()) |word| {
            if (!line_start and at + 1 + word.len > width) {
                try w.writeByte('\n');
                try w.splatByteAll(' ', hanging);
                at = hanging;
            } else if (!line_start) {
                try w.writeByte(' ');
                at += 1;
            }
            try w.writeAll(word);
            at += word.len;
            line_start = false;
        }
        first = false;
    }
    try w.writeByte('\n');
}

fn bold(t: Terminal, text: []const u8) Terminal.SetColorError!void {
    try coloured(t, .bold, text);
}

fn coloured(t: Terminal, color: Terminal.Color, text: []const u8) Terminal.SetColorError!void {
    try t.setColor(color);
    try t.writer.writeAll(text);
    try t.setColor(.reset);
}

fn heading(comptime group: options.Group) []const u8 {
    return switch (group) {
        .input => "Input",
        .simulation => "Simulation",
        .output => "Output",
        .server => "Server",
        .other => "Other",
    };
}

fn inGroup(comptime all: []const Option, group: options.Group) bool {
    for (all) |option| if (option.group == group) return true;
    return false;
}

const testing = std.testing;

fn render(comptime command: anytype, width: usize) ![]u8 {
    return renderIn(command, width, .no_color);
}

fn renderIn(comptime command: anytype, width: usize, mode: Terminal.Mode) ![]u8 {
    var out: Writer.Allocating = .init(testing.allocator);
    errdefer out.deinit();
    try write(command, .{ .writer = &out.writer, .mode = mode }, width);
    return out.toOwnedSlice();
}

test "the help lays out a command's table" {
    const text = try render(options.serve_waves, 100);
    defer testing.allocator.free(text);
    try testing.expectEqualStrings(
        \\Usage: xdyn serve-waves [options] <yaml file>...
        \\
        \\Serve the Airy wave model a YAML file describes over gRPC; without one, a built-in sea.
        \\
        \\Input:
        \\  -y, --yml <file>            YAML file describing the simulation, repeatable; a bare argument is
        \\                              one too. Several files are joined into one document.
        \\
        \\Server:
        \\  -p, --port <port>           Port to listen on, from 1024 to 65535. Default: 50051.
        \\
        \\Other:
        \\  -d, --debug                 Leave errors uncaught, so a debugger stops where one is thrown.
        \\  -h, --help                  Print this help.
        \\      --version               Print xdyn's version and the commit it was built from.
        \\
    , text);
}

test "every option of every command is in its help, within the width" {
    inline for (options.commands) |command| {
        const text = try render(command, 80);
        defer testing.allocator.free(text);
        inline for (command.options) |option|
            try testing.expect(std.mem.find(u8, text, "--" ++ option.long) != null);
        var lines = std.mem.splitScalar(u8, text, '\n');
        while (lines.next()) |line| try testing.expect(line.len <= 80);
    }
}

test "run's help lists the commands" {
    const text = try render(options.run, 80);
    defer testing.allocator.free(text);
    try testing.expect(std.mem.startsWith(u8, text, "Usage: xdyn [run] [options]"));
    inline for (options.commands) |command|
        try testing.expect(std.mem.find(u8, text, "\n  " ++ command.name ++ " ") != null);
}

test "colour adds escape codes and leaves the layout as it is" {
    const plain = try render(options.serve_cs, 80);
    defer testing.allocator.free(plain);
    const colour = try renderIn(options.serve_cs, 80, .escape_codes);
    defer testing.allocator.free(colour);
    try testing.expect(colour.len > plain.len);
    var stripped: std.ArrayList(u8) = .empty;
    defer stripped.deinit(testing.allocator);
    var i: usize = 0;
    while (i < colour.len) : (i += 1) {
        if (colour[i] == 0x1b) {
            i = std.mem.findScalarPos(u8, colour, i, 'm').?;
        } else try stripped.append(testing.allocator, colour[i]);
    }
    try testing.expectEqualStrings(plain, stripped.items);
}
