/*
 * xdyn_grpc_airy.cpp
 *
 */
#include <cstdlib>
#include <iostream>
#include <vector>

#include <google/protobuf/stubs/common.h>

#include "xdyn/c_api/xdyn.h"
#include "xdyn/cli/display_command_line_arguments.hpp"
#include "xdyn/cli/to_c_api.hpp"
#include "xdyn/servers/ServerOptions.hpp"
#include "xdyn/simulator_api/ErrorReporter.hpp"

constexpr const char* xdyn_grpc_airy_description =
    "This is the Airy wave gRPC server, based on xdyn";

po::options_description attach_command_line_arguments_to_options_description(
    WavesServerOptions& input_data);
po::options_description attach_command_line_arguments_to_options_description(
    WavesServerOptions& input_data)
{
    po::options_description desc("Options");
    desc.add_options()("help,h", "Show this help message")(
        "port,p",
        po::value<short unsigned int>(&input_data.port),
        "Port for the gRPC server. Default is 50051. Available values are 1024-65535 (2^16, but port 0 is reserved and unavailable and ports in range 1-1023 are privileged (application needs to be run as root to have access to those ports)")(
        "yml,y",
        po::value<std::vector<std::string>>(&input_data.yaml_filenames),
        "Name(s) of the YAML file(s)")(
        "debug,d",
        "Used by the application's support team to help error diagnosis. Allows us to pinpoint the exact location in code where the error occurred (do not catch exceptions), eg. for use in a debugger.");
    return desc;
}

bool parse_command_line_for_xdyn_grpc_airy(int argc, char** argv, WavesServerOptions& input_data);
bool parse_command_line_for_xdyn_grpc_airy(int argc, char** argv, WavesServerOptions& input_data)
{
    const po::options_description desc =
        attach_command_line_arguments_to_options_description(input_data);
    const BooleanArguments has = parse_input(argc, argv, desc);
    input_data.catch_exceptions = not(has.debug);
    if (has.help) {
        print_usage(std::cout, desc, argv[0], xdyn_grpc_airy_description);
        return false;
    }
    return true;
}

int display_help(char* argv, WavesServerOptions& input_data);
int display_help(char* argv, WavesServerOptions& input_data)
{
    const po::options_description desc =
        attach_command_line_arguments_to_options_description(input_data);
    print_usage(std::cout, desc, argv, xdyn_grpc_airy_description);
    return EXIT_SUCCESS;
}

int main(int argc, char** argv)  // NOLINT(bugprone-exception-escape): --debug leaves exceptions
                                 // uncaught for the debugger
{
    WavesServerOptions options;
    if (argc == 1)
        return display_help(argv[0], options);
    bool parsed = false;
    ErrorReporter error_outputter;
    error_outputter.run_and_report_errors([&parsed, &argc, &argv, &options] {
        parsed = parse_command_line_for_xdyn_grpc_airy(argc, argv, options);
    });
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
