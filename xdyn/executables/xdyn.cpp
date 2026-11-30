/*
 * xdyn.cpp
 *
 *  Created on: 17 avr. 2014
 *      Author: cady
 */

#include "xdyn/c_api/xdyn.h"

#include <cstdlib>
#include <vector>

#include <google/protobuf/stubs/common.h>

#include "xdyn/cli/parse_XdynCommandLineArguments.hpp"
#include "xdyn/cli/to_c_api.hpp"
#include "xdyn/simulator_api/ErrorReporter.hpp"
#include "xdyn/simulator_api/RunOptions.hpp"

int main(int argc, char** argv)  // NOLINT(bugprone-exception-escape): --debug leaves exceptions
                                 // uncaught for the debugger
{
    RunOptions options;
    if (argc == 1)
        return fill_input_or_display_help(argv[0], options);
    bool parsed = false;
    ErrorReporter error_outputter;
    error_outputter.run_and_report_errors([&parsed, &argc, &argv, &options] {
        parsed = parse_command_line_for_xdyn(argc, argv, options);
    });
    if (error_outputter.contains_errors())
        return EXIT_FAILURE;
    if (not(parsed))
        return EXIT_SUCCESS;
    std::vector<const char*> yaml;
    const auto c_options = to_c_api(options, yaml);
    const int status = xdyn_run(&c_options, nullptr, nullptr);
    google::protobuf::ShutdownProtobufLibrary();
    return status == XDYN_OK ? EXIT_SUCCESS : EXIT_FAILURE;
}
