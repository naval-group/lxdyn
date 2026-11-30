//! One table per command: the parser and the help are both generated from it, so they cannot disagree.
const std = @import("std");
const c = @import("c_api");

pub const Kind = enum { flag, string, number, port, files };

/// The help's headings, in this order.
pub const Group = enum { input, simulation, output, server, other };

pub const Option = struct {
    long: []const u8,
    short: ?u8 = null,
    /// The field it sets in the command's C options, `server.port` for a nested one. For `.files`,
    /// the prefix of the `_filenames` and `_count` pair.
    field: []const u8,
    kind: Kind,
    /// Set before the arguments are read, and shown in the help.
    default: ?[:0]const u8 = null,
    /// The help's name for the value, when the kind's is too vague.
    value: ?[]const u8 = null,
    group: Group,
    help: []const u8,
};

pub fn Command(comptime T: type) type {
    return struct {
        pub const Options = T;
        name: []const u8,
        summary: []const u8,
        /// What no option sets: a field whose zero means something.
        init: T = .{},
        options: []const Option,
    };
}

fn yml(comptime prefix: []const u8) Option {
    return .{ .long = "yml", .short = 'y', .field = prefix ++ "yaml", .kind = .files, .value = "file", .group = .input, .help = "YAML file describing the simulation, repeatable; a bare argument is one too. Several files are joined into one document." };
}

fn assetsPath(comptime prefix: []const u8) Option {
    return .{ .long = "assets-path", .field = prefix ++ "assets_path", .kind = .string, .value = "dir", .group = .input, .help = "Root directory the relative mesh and seabed paths in the YAML resolve against. Defaults to $XDYN_ASSETS_PATH, then to the first YAML file's directory. Paths on the command line stay relative to the working directory." };
}

const solver: Option = .{ .long = "solver", .short = 's', .field = "solver", .kind = .string, .value = "name", .default = "rk4", .group = .simulation, .help = "euler, rk4 or rkck: Euler, Runge-Kutta 4 or Runge-Kutta-Cash-Karp." };
const dt: Option = .{ .long = "dt", .field = "dt", .kind = .number, .group = .simulation, .help = "Time step, in seconds. Every solver keeps it fixed." };

fn debug(comptime prefix: []const u8) Option {
    return .{ .long = "debug", .short = 'd', .field = prefix ++ "debug", .kind = .flag, .group = .other, .help = "Leave errors uncaught, so a debugger stops where one is thrown." };
}

const server_options = [_]Option{
    .{ .long = "port", .short = 'p', .field = "server.port", .kind = .port, .group = .server, .help = "Port to listen on, from 1024 to 65535." },
    .{ .long = "address", .short = 'a', .field = "server.address", .kind = .string, .value = "address", .default = "127.0.0.1", .group = .server, .help = "Address the websocket server reports at startup. It listens on every interface." },
    .{ .long = "grpc", .short = 'g', .field = "server.grpc", .kind = .flag, .group = .server, .help = "Serve gRPC instead of JSON over a websocket." },
    .{ .long = "verbose", .short = 'v', .field = "server.verbose", .kind = .flag, .group = .other, .help = "Print every message the server receives and sends." },
    .{ .long = "websocket-debug", .short = 'w', .field = "server.websocket_debug", .kind = .flag, .group = .other, .help = "Print every websocket event: connections, payloads. Very chatty." },
    debug("server."),
};

pub const run: Command(c.xdyn_run_options) = .{
    .name = "run",
    .summary = "Simulate the bodies a YAML file describes, from --tstart to --tend.",
    .init = .{ .tend = std.math.nan(f64) },
    .options = &.{
        yml(""),
        assetsPath(""),
        solver,
        dt,
        .{ .long = "tstart", .field = "tstart", .kind = .number, .default = "0", .group = .simulation, .help = "Start time, in seconds." },
        .{ .long = "tend", .field = "tend", .kind = .number, .group = .simulation, .help = "End time, in seconds." },
        .{ .long = "output", .short = 'o', .field = "output", .kind = .string, .value = "file", .group = .output, .help = "Where the results go, in the format its extension names: csv, tsv, json, hdf5 or h5. A bare csv, tsv or json writes to the standard output; a ws:// or wss:// URL sends them over a websocket." },
        .{ .long = "waves", .short = 'w', .field = "wave_output", .kind = .string, .value = "file", .group = .output, .help = "Where the wave elevations the YAML's 'output' section asks for go. With an HDF5 or websocket output, they go there too." },
        debug(""),
    },
};

pub const serve_cs: Command(c.xdyn_cs_options) = .{
    .name = "serve-cs",
    .summary = "Serve a co-simulation: a client sends states and a horizon, xdyn integrates up to it.",
    .options = &([_]Option{ yml("server."), assetsPath("server."), solver, dt } ++ server_options),
};

pub const serve_me: Command(c.xdyn_me_options) = .{
    .name = "serve-me",
    .summary = "Serve a model exchange: a client sends states, xdyn returns their derivatives.",
    .options = &([_]Option{ yml("server."), assetsPath("server.") } ++ server_options),
};

pub const serve_waves: Command(c.xdyn_waves_options) = .{
    .name = "serve-waves",
    .summary = "Serve the Airy wave model a YAML file describes over gRPC; without one, a built-in sea.",
    .options = &.{
        yml(""),
        .{ .long = "port", .short = 'p', .field = "port", .kind = .port, .default = "50051", .group = .server, .help = "Port to listen on, from 1024 to 65535." },
        debug(""),
    },
};

pub const gz: Command(c.xdyn_gz_options) = .{
    .name = "gz",
    .summary = "Compute the righting lever (GZ) curve of the body a YAML file and an STL mesh describe.",
    .options = &.{
        yml(""),
        .{ .long = "stl", .short = 's', .field = "stl_filename", .kind = .string, .value = "file", .group = .input, .help = "The body's mesh, as an STL file." },
        .{ .long = "dphi", .field = "dphi", .kind = .number, .group = .simulation, .help = "Roll angle step, in degrees." },
        .{ .long = "phi_max", .field = "phi_max", .kind = .number, .group = .simulation, .help = "Largest roll angle, in degrees." },
        .{ .long = "csv", .short = 'c', .field = "output_csv", .kind = .string, .value = "file", .group = .output, .help = "CSV file the curve goes to. Without it, the standard output." },
    },
};

/// Every command takes them; the parser handles them before the table.
pub const help: Option = .{ .long = "help", .short = 'h', .field = "", .kind = .flag, .group = .other, .help = "Print this help." };
pub const version: Option = .{ .long = "version", .field = "", .kind = .flag, .group = .other, .help = "Print xdyn's version and the commit it was built from." };

/// `xdyn <name>` reaches each; a command line without one is `run`'s.
pub const commands = .{ run, serve_cs, serve_me, serve_waves, gz };
