#pragma once

#include <string>

#include "xdyn/input/YamlSimulatorInput.hpp"

class SimulatorYamlParser {
public:
    explicit SimulatorYamlParser(const std::string& data);
    YamlSimulatorInput parse() const;

private:
    const std::string contents;
};
