#pragma once

#include <boost/program_options.hpp>

#include "xdyn/servers/ServerOptions.hpp"

boost::program_options::options_description get_options_description(WavesServerOptions& input_data);
// false when it printed the help instead of filling input_data
bool get_input_data(int argc, char** argv, WavesServerOptions& input_data);
int display_help(char* argv, WavesServerOptions& input_data);
