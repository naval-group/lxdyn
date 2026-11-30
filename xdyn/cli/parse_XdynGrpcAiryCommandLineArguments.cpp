#include "xdyn/cli/parse_XdynGrpcAiryCommandLineArguments.hpp"

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include "xdyn/cli/display_command_line_arguments.hpp"

namespace {
constexpr const char* xdyn_grpc_airy_description =
    "This is the Airy wave gRPC server, based on xdyn";
}

po::options_description get_options_description(WavesServerOptions& input_data)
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

bool get_input_data(int argc, char** argv, WavesServerOptions& input_data)
{
    const po::options_description desc = get_options_description(input_data);
    const BooleanArguments has = parse_input(argc, argv, desc);
    input_data.catch_exceptions = not(has.debug);
    if (has.help) {
        print_usage(std::cout, desc, argv[0], xdyn_grpc_airy_description);
        return false;
    }
    return true;
}

int display_help(char* argv, WavesServerOptions& input_data)
{
    const po::options_description desc = get_options_description(input_data);
    print_usage(std::cout, desc, argv, xdyn_grpc_airy_description);
    return EXIT_SUCCESS;
}
