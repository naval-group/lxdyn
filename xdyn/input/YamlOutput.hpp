#pragma once

#include <string>
#include <vector>

struct YamlOutput {
    std::string filename;
    std::string format;
    std::string address;
    short unsigned int port{};
    std::vector<std::string> data;
    bool full_output{false};
};
