/*
 * xdyn_grpc_airy.cpp
 *
 */
#include <cstdlib>
#include <vector>

#include <google/protobuf/stubs/common.h>

#include "xdyn/c_api/xdyn.h"
#include "xdyn/cli/parse_XdynGrpcAiryCommandLineArguments.hpp"
#include "xdyn/cli/to_c_api.hpp"
#include "xdyn/servers/ServerOptions.hpp"
#include "xdyn/simulator_api/ErrorReporter.hpp"

int main(int argc, char** argv)  // NOLINT(bugprone-exception-escape): --debug leaves exceptions
                                 // uncaught for the debugger
{
    WavesServerOptions options;
    if (argc == 1)
        return display_help(argv[0], options);
    bool parsed = false;
    ErrorReporter error_outputter;
    error_outputter.run_and_report_errors(
        [&parsed, &argc, &argv, &options] { parsed = get_input_data(argc, argv, options); });
    if (error_outputter.contains_errors())
        return EXIT_FAILURE;
    if (not(parsed))
        return EXIT_SUCCESS;
    std::vector<const char*> yaml;
    const auto c_options = to_c_api(options, yaml);
    const int status = xdyn_serve_waves(&c_options, nullptr, nullptr);
    google::protobuf::ShutdownProtobufLibrary();
    return status == XDYN_OK ? EXIT_SUCCESS : EXIT_FAILURE;
}
