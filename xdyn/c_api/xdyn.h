#pragma once

// NOLINTBEGIN(modernize-use-using,modernize-deprecated-headers): this header is C
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
    #define XDYN_NOEXCEPT noexcept
#else
    #define XDYN_NOEXCEPT
#endif

typedef enum
{
    XDYN_INFO,
    XDYN_WARNING,
    XDYN_ERROR
} xdyn_severity;

// Who acts on an error. A command returns one, XDYN_OK on success.
typedef enum
{
    XDYN_OK,
    XDYN_INVALID_INPUT,
    XDYN_SIMULATION_ERROR,
    XDYN_INTERNAL_ERROR,
    XDYN_NETWORK_ERROR
} xdyn_status;

// The strings live only for the callback's call; none is NULL, and an absent one is "".
typedef struct {
    xdyn_severity severity;
    xdyn_status status;
    const char* source;
    const char* message;
    const char* hint;
    const char* location;
} xdyn_diagnostic;

// Called one diagnostic at a time, from whichever thread reports it: a server's threads too.
// A NULL callback leaves diagnostics on stderr.
typedef void (*xdyn_diagnostic_fn)(const xdyn_diagnostic* diagnostic, void* ctx);

// A NULL string takes the command line's default; a number has none, since zero is a value. With
// debug set, nothing is caught, so an exception ends the process where a debugger can stop on it.
typedef struct {
    const char* const* yaml_filenames;
    size_t yaml_count;
    const char* solver;
    const char* output;
    const char* wave_output;
    const char* assets_path;
    double dt;
    double tstart;
    // NaN when not given
    double tend;
    bool debug;
    // the command line as typed, which the HDF5 output records
    const char* command_line;
} xdyn_run_options;

typedef struct {
    const char* const* yaml_filenames;
    size_t yaml_count;
    const char* assets_path;
    const char* address;
    unsigned short port;
    bool verbose;
    bool websocket_debug;
    bool grpc;
    bool debug;
} xdyn_server_options;

typedef struct {
    xdyn_server_options server;
    const char* solver;
    double dt;
} xdyn_cs_options;

typedef struct {
    xdyn_server_options server;
} xdyn_me_options;

// Without a YAML file, the server serves a built-in sea.
typedef struct {
    const char* const* yaml_filenames;
    size_t yaml_count;
    unsigned short port;
    bool debug;
} xdyn_waves_options;

typedef struct {
    const char* const* yaml_filenames;
    size_t yaml_count;
    const char* stl_filename;
    // NULL or "" writes to stdout
    const char* output_csv;
    double dphi;
    double phi_max;
} xdyn_gz_options;

// Each runs one command and returns its xdyn_status; a server returns once it stops.
int xdyn_run(const xdyn_run_options* options, xdyn_diagnostic_fn fn, void* ctx) XDYN_NOEXCEPT;
int xdyn_serve_cs(const xdyn_cs_options* options, xdyn_diagnostic_fn fn, void* ctx) XDYN_NOEXCEPT;
int xdyn_serve_me(const xdyn_me_options* options, xdyn_diagnostic_fn fn, void* ctx) XDYN_NOEXCEPT;
int xdyn_serve_waves(const xdyn_waves_options* options, xdyn_diagnostic_fn fn, void* ctx)
    XDYN_NOEXCEPT;
int xdyn_gz(const xdyn_gz_options* options, xdyn_diagnostic_fn fn, void* ctx) XDYN_NOEXCEPT;

#undef XDYN_NOEXCEPT
#ifdef __cplusplus
}
#endif
// NOLINTEND(modernize-use-using,modernize-deprecated-headers)
