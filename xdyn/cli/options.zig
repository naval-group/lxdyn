//! One table per command: the parser and the help are both generated from it, so they cannot disagree.
const std = @import("std");
const c = @import("c_api");

pub const Kind = enum { flag, string, number, port };

/// The help's headings, in this order.
pub const Group = enum { input, simulation, output, server, other };

pub const Option = struct {
    long: []const u8,
    short: ?u8 = null,
    /// The field it sets in the command's C options, `server.port` for a nested one.
    field: []const u8,
    kind: Kind,
    /// Set before the arguments are read, and shown in the help.
    default: ?[:0]const u8 = null,
    /// The help's name for the value, when the kind's is too vague.
    value: ?[]const u8 = null,
    /// Shown in the usage line. The C++ checks it, so every caller of the C API gets the same error.
    required: bool = false,
    group: Group,
    help: []const u8,
};

/// The bare arguments: the prefix of the `_filenames` and `_count` pair they fill.
pub const Files = struct {
    field: []const u8,
    optional: bool = false,
};

pub fn Command(comptime T: type) type {
    return struct {
        pub const Options = T;
        name: []const u8,
        /// The overview's line, short enough for 80 columns.
        brief: []const u8,
        summary: []const u8,
        /// What no option sets: a field whose zero means something.
        init: T = .{},
        files: Files,
        options: []const Option,
        /// Defaults that depend on another option, applied once the arguments are read.
        resolve: ?*const fn (*T) void = null,
    };
}

fn assetsPath(comptime prefix: []const u8) Option {
    return .{ .long = "assets-path", .field = prefix ++ "assets_path", .kind = .string, .value = "dir", .group = .input, .help = "Root directory the relative mesh and seabed paths in the YAML resolve against. Defaults to $XDYN_ASSETS_PATH, then to the first YAML file's directory. Paths on the command line stay relative to the working directory." };
}

const solver: Option = .{ .long = "solver", .short = 's', .field = "solver", .kind = .string, .value = "name", .default = "rk4", .group = .simulation, .help = "euler, rk4 or rkck: Euler, Runge-Kutta 4 or Runge-Kutta-Cash-Karp." };
const dt: Option = .{ .long = "dt", .field = "dt", .kind = .number, .value = "s", .default = "0.1", .group = .simulation, .help = "Time step. Every solver keeps it fixed." };

fn debug(comptime prefix: []const u8) Option {
    return .{ .long = "debug", .short = 'd', .field = prefix ++ "debug", .kind = .flag, .group = .other, .help = "Leave errors uncaught, so a debugger stops where one is thrown." };
}

pub const websocket_port = 9002;
pub const grpc_port = 50051;

const server_options = [_]Option{
    .{ .long = "port", .short = 'p', .field = "server.port", .kind = .port, .group = .server, .help = std.fmt.comptimePrint("Port to listen on, on every interface, from 1024 to 65535. Default: {d}, or {d} with --grpc.", .{ websocket_port, grpc_port }) },
    .{ .long = "grpc", .short = 'g', .field = "server.grpc", .kind = .flag, .group = .server, .help = "Serve gRPC instead of JSON over a websocket." },
    .{ .long = "verbose", .short = 'v', .field = "server.verbose", .kind = .flag, .group = .other, .help = "Print every message the server receives and sends." },
    .{ .long = "websocket-debug", .field = "server.websocket_debug", .kind = .flag, .group = .other, .help = "Print every websocket event: connections, payloads. Very chatty." },
    debug("server."),
};

fn serverPort(server: *c.xdyn_server_options) void {
    if (server.port == 0) server.port = if (server.grpc) grpc_port else websocket_port;
}

pub const run: Command(c.xdyn_run_options) = .{
    .name = "run",
    .brief = "Run a scenario from --tstart to --tend and write the results",
    .summary = "Simulate the bodies the YAML files describe, from --tstart to --tend, and write the results.",
    .init = .{ .tend = std.math.nan(f64) },
    .files = .{ .field = "yaml" },
    .options = &.{
        assetsPath(""),
        solver,
        dt,
        .{ .long = "tstart", .field = "tstart", .kind = .number, .value = "s", .default = "0", .group = .simulation, .help = "Start time." },
        .{ .long = "tend", .field = "tend", .kind = .number, .value = "s", .required = true, .group = .simulation, .help = "End time." },
        .{ .long = "output", .short = 'o', .field = "output", .kind = .string, .value = "file", .group = .output, .help = "Where the results go, in the format its extension names: csv, tsv, json, hdf5 or h5. A bare csv, tsv or json writes to the standard output; a ws:// or wss:// URL sends them over a websocket. Without it, only the YAML's 'output' section writes." },
        .{ .long = "waves", .short = 'w', .field = "wave_output", .kind = .string, .value = "file", .group = .output, .help = "Where the wave elevations the YAML's 'output' section asks for go. With an HDF5 or websocket output, they go there too." },
        debug(""),
    },
};

pub const serve_cs: Command(c.xdyn_cs_options) = .{
    .name = "serve-cs",
    .brief = "Co-simulation server: the client steps, xdyn integrates",
    .summary = "Serve a co-simulation: a client sends states and a horizon, xdyn integrates up to it.",
    .files = .{ .field = "server.yaml" },
    .options = &([_]Option{ assetsPath("server."), solver, dt } ++ server_options),
    .resolve = struct {
        fn f(o: *c.xdyn_cs_options) void {
            serverPort(&o.server);
        }
    }.f,
};

pub const serve_me: Command(c.xdyn_me_options) = .{
    .name = "serve-me",
    .brief = "Model-exchange server: the client integrates xdyn's derivatives",
    .summary = "Serve a model exchange: a client sends states, xdyn returns their derivatives.",
    .files = .{ .field = "server.yaml" },
    .options = &([_]Option{assetsPath("server.")} ++ server_options),
    .resolve = struct {
        fn f(o: *c.xdyn_me_options) void {
            serverPort(&o.server);
        }
    }.f,
};

pub const serve_waves: Command(c.xdyn_waves_options) = .{
    .name = "serve-waves",
    .brief = "Serve the Airy wave model over gRPC",
    .summary = "Serve the Airy wave model a YAML file describes over gRPC; without one, a built-in sea.",
    .files = .{ .field = "yaml", .optional = true },
    .options = &.{
        .{ .long = "port", .short = 'p', .field = "port", .kind = .port, .default = std.fmt.comptimePrint("{d}", .{grpc_port}), .group = .server, .help = "Port to listen on, on every interface, from 1024 to 65535." },
        debug(""),
    },
};

pub const gz: Command(c.xdyn_gz_options) = .{
    .name = "gz",
    .brief = "Righting-lever (GZ) curve of a body",
    .summary = "Compute the righting lever (GZ) curve of the body a YAML file and an STL mesh describe.",
    .files = .{ .field = "yaml" },
    .options = &.{
        .{ .long = "stl", .short = 's', .field = "stl_filename", .kind = .string, .value = "file", .required = true, .group = .input, .help = "The body's mesh, as an STL file." },
        .{ .long = "dphi", .field = "dphi", .kind = .number, .value = "deg", .required = true, .group = .simulation, .help = "Roll angle step." },
        .{ .long = "phi_max", .field = "phi_max", .kind = .number, .value = "deg", .required = true, .group = .simulation, .help = "Largest roll angle: the curve runs from -phi_max to phi_max." },
        .{ .long = "csv", .short = 'c', .field = "output_csv", .kind = .string, .value = "file", .group = .output, .help = "CSV file the curve goes to. Without it, the standard output." },
    },
};

/// Every command takes them; the parser handles them before the table.
pub const quiet: Option = .{ .long = "quiet", .short = 'q', .field = "", .kind = .flag, .group = .other, .help = "Print no recap of the settings, and no closing line." };
pub const help: Option = .{ .long = "help", .short = 'h', .field = "", .kind = .flag, .group = .other, .help = "Print this help." };
pub const version: Option = .{ .long = "version", .field = "", .kind = .flag, .group = .other, .help = "Print xdyn's version, the commit it was built from, and its copyright." };

/// `xdyn <name>` reaches each; a command line without one is `run`'s.
pub const commands = .{ run, serve_cs, serve_me, serve_waves, gz };
