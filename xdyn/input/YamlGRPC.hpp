#pragma once

#include <string>

#include "xdyn/input/YamlWaveOutput.hpp"

struct YamlGRPC {
    std::string url;
    std::string rest_of_the_yaml;
    /// Defines what wave data is outputted during the simulation & how it is generated
    YamlWaveOutput output;
};
