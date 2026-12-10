#pragma once

#include <string>

#include "xdyn/input/YamlCoordinates.hpp"

struct YamlPoint : public YamlCoordinates {
    YamlPoint();
    explicit YamlPoint(const YamlCoordinates& c);
    std::string name;
    std::string frame;
};
