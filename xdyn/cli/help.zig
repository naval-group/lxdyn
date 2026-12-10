//! A command's help, generated from its table and wrapped to the terminal.
const std = @import("std");
const options = @import("options.zig");
const Option = options.Option;
const Writer = std.Io.Writer;
const Terminal = std.Io.Terminal;

const indent = 2;
/// Where descriptions start; a longer option name puts its description on the next line.
const description_column = 30;
/// Where the overview's command descriptions start: past the longest name.
const command_column = 16;
/// Past "Usage: ", where a usage line too long for the terminal continues.
const usage_column = 7;

/// Above every help: which build this is, and what xdyn is.
pub fn header(t: Terminal, version: []const u8, commit: []const u8) Terminal.SetColorError!void {
    try t.setColor(.bold);
    try t.writer.print("xdyn {s}", .{version});
    try t.setColor(.reset);
    try t.writer.print(" ({s}), the lightweight maritime simulator\n\n", .{commit});
}

/// What `xdyn --version` prints below the version.
pub const copyright =
    \\(c) 2014-2015, IRT Jules Verne (https://www.irt-jules-verne.fr/),
    \\               SIREHNA (https://www.sirehna.com/),
    \\               Naval Group (https://www.naval-group.com/en/),
    \\               Bureau Veritas (https://www.bureauveritas.fr/),
    \\               Hydrocean (https://marine-offshore.bureauveritas.com/bvsolutions),
    \\               STX France (https://chantiers-atlantique.com/en/),
    \\               LHEEA (https://lheea.ec-nantes.fr/)
    \\for the initial version, created during the project 'Bassin Numerique (IRT Jules Verne)'.
    \\(c) 2015-2022 SIREHNA & Naval Group for all subsequent versions.
    \\(c) 2023-present Naval Group (https://www.naval-group.com/en/) for lxdyn.
    \\
;

const examples = [_][]const u8{
    "xdyn run ship.yml --tend 60 -o results.h5",
    "xdyn serve-cs bluerov.yml --dt 0.2",
};

/// `xdyn --help`, and `xdyn` alone: the commands, then how to go further.
pub fn overview(t: Terminal, terminal_width: usize) Terminal.SetColorError!void {
    const w = t.writer;
    const width = @max(terminal_width, description_column + 30);
    try bold(t, "Usage:");
    try w.writeAll(" xdyn <command> [options] <file.yml>...\n\n");
    try bold(t, "Commands:");
    try w.writeByte('\n');
    inline for (options.commands) |command| {
        try w.splatByteAll(' ', indent);
        try coloured(t, .cyan, command.name);
        try w.splatByteAll(' ', command_column - indent - command.name.len);
        try paragraph(w, command.brief, command_column, command_column, width);
    }
    try w.writeByte('\n');
    try bold(t, "Examples:");
    try w.writeByte('\n');
    for (examples) |example| {
        try w.splatByteAll(' ', indent);
        try w.print("{s}\n", .{example});
    }
    try w.writeByte('\n');
    try paragraph(w, "'xdyn <command> --help' lists a command's options;\n'xdyn --version' prints the version and the copyright.", 0, 0, width);
}

/// A command's help: headings in bold and option names in cyan, when `t` takes colour.
pub fn write(comptime command: anytype, t: Terminal, terminal_width: usize) Terminal.SetColorError!void {
    const w = t.writer;
    const width = @max(terminal_width, description_column + 30);
    try bold(t, "Usage:");
    try w.writeByte(' ');
    try paragraph(w, comptime usage(command), usage_column, usage_column, width);
    try w.writeByte('\n');
    try paragraph(w, command.summary ++ "\nSeveral YAML files are read as one document.", 0, 0, width);
    const all = command.options ++ [_]Option{ options.quiet, options.help, options.version };
    inline for (comptime std.meta.tags(options.Group)) |group| {
        if (comptime inGroup(all, group)) {
            try w.writeByte('\n');
            try bold(t, comptime heading(group) ++ ":");
            try w.writeByte('\n');
            inline for (all) |option| if (option.group == group) try entry(option, t, width);
        }
    }
}

/// `xdyn gz [options] --stl <file> … <file.yml>...`: what a working command line cannot leave out.
fn usage(comptime command: anytype) []const u8 {
    var line: []const u8 = "xdyn " ++ command.name ++ " [options]";
    for (command.options) |option| if (option.required) {
        line = line ++ " --" ++ option.long ++ " <" ++ valueName(option) ++ ">";
    };
    return line ++ if (command.files.optional) " [<file.yml>...]" else " <file.yml>...";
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
    const required = if (option.required) " Required." else "";
    try paragraph(w, option.help ++ default ++ required, description_column, description_column, width);
}

/// `-s, --solver <name>`, aligned whether or not there is a short form.
fn label(comptime option: Option) []const u8 {
    const short = if (option.short) |s| std.fmt.comptimePrint("-{c}, ", .{s}) else "    ";
    if (option.kind == .flag) return short ++ "--" ++ option.long;
    return short ++ "--" ++ option.long ++ " <" ++ valueName(option) ++ ">";
}

fn valueName(comptime option: Option) []const u8 {
    return option.value orelse switch (option.kind) {
        .flag => unreachable,
        .string => "value",
        .number => "number",
        .port => "port",
    };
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

test "every description starts at one column, and wraps back to it" {
    inline for (options.commands) |command| {
        const text = try render(command, 80);
        defer testing.allocator.free(text);
        var in_options = false;
        var lines = std.mem.splitScalar(u8, text, '\n');
        while (lines.next()) |line| {
            if (line.len == 0) continue;
            if (line[0] != ' ') {
                in_options = std.mem.endsWith(u8, line, ":");
                continue;
            }
            if (!in_options) continue;
            const first = firstNonSpace(line, 0);
            if (line[first] == '-' and first < description_column) {
                // A label too long for its column leaves the line to itself.
                const gap = std.mem.find(u8, line[first..], "  ") orelse continue;
                try testing.expectEqual(description_column, firstNonSpace(line, first + gap));
            } else try testing.expectEqual(description_column, first);
        }
    }
}

fn firstNonSpace(line: []const u8, from: usize) usize {
    var i = from;
    while (i < line.len and line[i] == ' ') i += 1;
    return i;
}

test "an option's default is in its help" {
    const text = try render(options.serve_waves, 100);
    defer testing.allocator.free(text);
    try testing.expect(std.mem.find(u8, text, std.fmt.comptimePrint("{d}", .{options.grpc_port})) != null);
}

test "the usage line names what a command cannot do without" {
    try testing.expectEqualStrings("xdyn run [options] --tend <s> <file.yml>...", comptime usage(options.run));
    try testing.expectEqualStrings("xdyn gz [options] --stl <file> --dphi <deg> --phi_max <deg> <file.yml>...", comptime usage(options.gz));
}

test "every option of every command is in its help, within the width" {
    inline for (options.commands) |command| {
        const text = try render(command, 80);
        defer testing.allocator.free(text);
        inline for (command.options) |option|
            try testing.expect(std.mem.find(u8, text, "--" ++ option.long) != null);
        try expectWithin(text, 80);
    }
}

test "the overview lists every command, within the width" {
    var out: Writer.Allocating = .init(testing.allocator);
    defer out.deinit();
    try overview(.{ .writer = &out.writer, .mode = .no_color }, 80);
    const text = out.written();
    try testing.expect(std.mem.startsWith(u8, text, "Usage: xdyn <command>"));
    inline for (options.commands) |command|
        try testing.expect(std.mem.find(u8, text, "\n  " ++ command.name ++ " ") != null);
    try expectWithin(text, 80);
}

fn expectWithin(text: []const u8, width: usize) !void {
    var lines = std.mem.splitScalar(u8, text, '\n');
    while (lines.next()) |line| try testing.expect(line.len <= width);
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
