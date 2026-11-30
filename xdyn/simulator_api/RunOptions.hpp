#pragma once

#include <limits>
#include <string>
#include <vector>

struct RunOptions {
    std::vector<std::string> yaml_filenames;
    std::string solver{"rk4"};
    std::string output_filename;
    std::string wave_output;
    std::string assets_path;
    double initial_timestep{0};
    double tstart{0};
    // NaN until set, so a missing --tend differs from --tend 0
    double tend{std::numeric_limits<double>::quiet_NaN()};
    bool catch_exceptions{false};
    // as typed, for the HDF5 output: empty when no command line ran the simulation
    std::string command_line;
};

void validate(const RunOptions& options);
