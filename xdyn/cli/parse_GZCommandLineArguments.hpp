#pragma once

#include <boost/program_options.hpp>

#include "xdyn/gz_curves/gz.hpp"

boost::program_options::options_description gz_options(GZOptions& input_data);
// false when it printed the help instead of filling input_data
bool get_input_data(int argc, char** argv, GZOptions& input_data);
