#pragma once

#include "xdyn/input/YamlBody.hpp"
#include "xdyn/input/YamlController.hpp"
#include "xdyn/input/YamlEnvironmentalConstants.hpp"
#include "xdyn/input/YamlModel.hpp"
#include "xdyn/input/YamlRotation.hpp"
#include "xdyn/input/YamlTimeSeries.hpp"

struct YamlSimulatorInput {
    YamlRotation rotations;
    YamlEnvironmentalConstants environmental_constants;
    std::vector<YamlModel> environment;
    std::vector<YamlBody> bodies;
    std::vector<YamlTimeSeries> setpoints;
    std::vector<YamlController> controllers;
    std::vector<YamlTimeSeries> commands;
};
