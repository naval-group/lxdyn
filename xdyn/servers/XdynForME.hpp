#pragma once

#include <string>

#include "xdyn/input/YamlState.hpp"
#include "xdyn/servers/ConfBuilder.hpp"
#include "xdyn/servers/SimServerInputs.hpp"

class XdynForME {
public:
    explicit XdynForME(const std::string& yaml_model);
    YamlState handle(const YamlSimServerInputs& request);
    YamlState handle(const SimServerInputs& request);
    double get_Tmax() const;

private:
    XdynForME();
    ConfBuilder builder;
};
