#pragma once

#include <ostream>
#include <string>

#include "xdyn/input/YamlAngle.hpp"
#include "xdyn/input/YamlCoordinates.hpp"

struct YamlPosition {
    YamlPosition();
    YamlPosition(const YamlCoordinates& c, const YamlAngle& a, const std::string& frame);
    YamlCoordinates coordinates;
    YamlAngle angle;
    std::string frame;
    static YamlPosition Origin(const std::string& frame);
};

std::ostream& operator<<(std::ostream& os, const YamlPosition& w);
