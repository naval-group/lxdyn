#include "xdyn/cli/parity/cpp_parsers.hpp"

#include <algorithm>
#include <exception>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "xdyn/cli/parse_GZCommandLineArguments.hpp"
#include "xdyn/cli/parse_XdynCommandLineArguments.hpp"
#include "xdyn/cli/parse_XdynForCSCommandLineArguments.hpp"
#include "xdyn/cli/parse_XdynForMECommandLineArguments.hpp"
#include "xdyn/cli/parse_XdynGrpcAiryCommandLineArguments.hpp"
#include "xdyn/cli/to_c_api.hpp"

namespace {
template <typename Options, typename COptions>
int parse(
    const int argc,
    char** argv,
    COptions* out,
    char* error,
    const size_t size,
    bool (*parser)(int, char**, Options&))
{
    static Options options;
    static std::vector<const char*> yaml;
    options = Options();
    std::ostringstream help;
    auto* const cout = std::cout.rdbuf(help.rdbuf());
    int ret = 0;
    try {
        // Each main shows the help when given no argument.
        ret = (argc > 1 and parser(argc, argv, options)) ? 0 : 1;
    } catch (const std::exception& e) {
        const std::string message = e.what();
        const size_t n = std::min(message.size(), size - 1);
        message.copy(error, n);
        error[n] = '\0';
        ret = 2;
    }
    std::cout.rdbuf(cout);
    if (ret == 0)
        *out = to_c_api(options, yaml);
    return ret;
}
}  // namespace

int xdyn_cpp_parse_run(int argc, char** argv, xdyn_run_options* out, char* error, size_t size)
{
    return parse<RunOptions>(argc, argv, out, error, size, parse_command_line_for_xdyn);
}

int xdyn_cpp_parse_cs(int argc, char** argv, xdyn_cs_options* out, char* error, size_t size)
{
    return parse<CoSimulationServerOptions>(argc, argv, out, error, size, get_input_data);
}

int xdyn_cpp_parse_me(int argc, char** argv, xdyn_me_options* out, char* error, size_t size)
{
    return parse<ModelExchangeServerOptions>(argc, argv, out, error, size, get_input_data);
}

int xdyn_cpp_parse_waves(int argc, char** argv, xdyn_waves_options* out, char* error, size_t size)
{
    return parse<WavesServerOptions>(argc, argv, out, error, size, get_input_data);
}

int xdyn_cpp_parse_gz(int argc, char** argv, xdyn_gz_options* out, char* error, size_t size)
{
    return parse<GZOptions>(argc, argv, out, error, size, get_input_data);
}
