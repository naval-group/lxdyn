#include <string>
#include <vector>

#include "xdyn/c_api/xdyn.h"
#include "xdyn/exceptions/Diagnostic.hpp"
#include "xdyn/exceptions/InvalidInputException.hpp"
#include "xdyn/gz_curves/gz.hpp"
#include "xdyn/servers/ServerOptions.hpp"
#include "xdyn/servers/serve_cs.hpp"
#include "xdyn/servers/serve_me.hpp"
#include "xdyn/servers/serve_waves.hpp"
#include "xdyn/simulator_api/ErrorReporter.hpp"
#include "xdyn/simulator_api/RunOptions.hpp"
#include "xdyn/simulator_api/run.hpp"

static_assert(
    int(xdyn::Severity::warning) == XDYN_WARNING && int(xdyn::Severity::error) == XDYN_ERROR);
static_assert(
    int(xdyn::ErrorStatus::OK) == XDYN_OK &&
    int(xdyn::ErrorStatus::NETWORK_ERROR) == XDYN_NETWORK_ERROR);

namespace {
void assign(std::string& to, const char* from)
{
    if (from)
        to = from;
}

std::vector<std::string> strings(const char* const* items, const size_t count)
{
    std::vector<std::string> ret;
    for (size_t i = 0; i < count; ++i)
        if (items[i])
            ret.emplace_back(items[i]);
    return ret;
}

void forward(const xdyn::Diagnostic& d, const xdyn_diagnostic_fn fn, void* ctx)
{
    const xdyn_diagnostic c{
        static_cast<xdyn_severity>(d.severity),
        static_cast<xdyn_status>(d.status),
        d.source.c_str(),
        d.message.c_str(),
        d.hint.c_str(),
        d.location.c_str()};
    fn(&c, ctx);
}

template <typename COptions, typename Command>
int run_command(
    const COptions* options,
    const bool debug,
    const xdyn_diagnostic_fn fn,
    void* ctx,
    const Command& command)
{
    const xdyn::DiagnosticSink sink =
        fn ? xdyn::DiagnosticSink([fn, ctx](const xdyn::Diagnostic& d) { forward(d, fn, ctx); })
           : xdyn::DiagnosticSink(xdyn::write_to_stderr);
    ErrorReporter reporter;
    xdyn::with_diagnostic_sink(sink, [options, debug, &command, &reporter] {
        if (not(options)) {
            reporter.run_and_report_errors(
                [] { THROW(__PRETTY_FUNCTION__, InvalidInputException, "No options given."); });
        } else if (debug) {
            command(*options);
        } else {
            reporter.run_and_report_errors([options, &command] { command(*options); });
        }
    });
    return static_cast<int>(reporter.get_status());
}

void assign(ServerOptions& to, const xdyn_server_options& from)
{
    to.yaml_filenames = strings(from.yaml_filenames, from.yaml_count);
    assign(to.assets_path, from.assets_path);
    assign(to.address, from.address);
    to.port = from.port;
    to.verbose = from.verbose;
    to.show_websocket_debug_information = from.websocket_debug;
    to.grpc = from.grpc;
}
}  // namespace

// NOLINTBEGIN(bugprone-exception-escape): with debug set, an exception ends the process for the
// debugger

int xdyn_run(const xdyn_run_options* options, const xdyn_diagnostic_fn fn, void* ctx) noexcept
{
    return run_command(
        options,
        options and options->debug,
        fn,
        ctx,
        [](const xdyn_run_options& from) {
            RunOptions to;
            to.yaml_filenames = strings(from.yaml_filenames, from.yaml_count);
            assign(to.solver, from.solver);
            assign(to.output_filename, from.output);
            assign(to.wave_output, from.wave_output);
            assign(to.assets_path, from.assets_path);
            to.initial_timestep = from.dt;
            to.tstart = from.tstart;
            to.tend = from.tend;
            assign(to.command_line, from.command_line);
            run(to);
        });
}

int xdyn_serve_cs(const xdyn_cs_options* options, const xdyn_diagnostic_fn fn, void* ctx) noexcept
{
    return run_command(
        options,
        options and options->server.debug,
        fn,
        ctx,
        [](const xdyn_cs_options& from) {
            CoSimulationServerOptions to;
            assign(to, from.server);
            assign(to.solver, from.solver);
            to.initial_timestep = from.dt;
            serve_cs(to);
        });
}

int xdyn_serve_me(const xdyn_me_options* options, const xdyn_diagnostic_fn fn, void* ctx) noexcept
{
    return run_command(
        options,
        options and options->server.debug,
        fn,
        ctx,
        [](const xdyn_me_options& from) {
            ModelExchangeServerOptions to;
            assign(to, from.server);
            serve_me(to);
        });
}

int xdyn_serve_waves(
    const xdyn_waves_options* options,
    const xdyn_diagnostic_fn fn,
    void* ctx) noexcept
{
    return run_command(
        options,
        options and options->debug,
        fn,
        ctx,
        [](const xdyn_waves_options& from) {
            WavesServerOptions to;
            to.yaml_filenames = strings(from.yaml_filenames, from.yaml_count);
            to.port = from.port;
            serve_waves(to);
        });
}

int xdyn_gz(const xdyn_gz_options* options, const xdyn_diagnostic_fn fn, void* ctx) noexcept
{
    return run_command(options, false, fn, ctx, [](const xdyn_gz_options& from) {
        GZOptions to;
        to.yaml_files = strings(from.yaml_filenames, from.yaml_count);
        assign(to.stl_filename, from.stl_filename);
        assign(to.output_csv_file, from.output_csv);
        to.dphi = from.dphi;
        to.phi_max = from.phi_max;
        gz(to);
    });
}

// NOLINTEND(bugprone-exception-escape)
