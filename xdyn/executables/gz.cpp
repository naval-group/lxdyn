/*
 * gz.cpp
 *
 *  Created on: Apr 2, 2015
 *      Author: cady
 */

#include "xdyn/gz_curves/gz.hpp"

#include <cstdlib>
#include <exception>
#include <iostream>
#include <vector>

#include <google/protobuf/stubs/common.h>

#include "xdyn/c_api/xdyn.h"
#include "xdyn/cli/parse_GZCommandLineArguments.hpp"
#include "xdyn/cli/to_c_api.hpp"

int main(int argc, char** argv)
{
    GZOptions options;
    try {
        if (not(get_input_data(argc, argv, options)))
            return EXIT_SUCCESS;
    } catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }
    std::vector<const char*> yaml;
    const auto c_options = to_c_api(options, yaml);
    const int status = xdyn_gz(&c_options, nullptr, nullptr);
    google::protobuf::ShutdownProtobufLibrary();
    return status == XDYN_OK ? EXIT_SUCCESS : EXIT_FAILURE;
}
