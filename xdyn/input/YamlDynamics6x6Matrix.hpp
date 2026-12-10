#pragma once

#include <string>
#include <vector>

struct YamlDynamics6x6Matrix {
    bool read_from_file{false};
    std::string hdb_filename;
    std::string precal_filename;
    std::string frame;
    bool row_convention_xdyn_with_z_down{true};
    std::vector<double> row_1;
    std::vector<double> row_2;
    std::vector<double> row_3;
    std::vector<double> row_4;
    std::vector<double> row_5;
    std::vector<double> row_6;
};
