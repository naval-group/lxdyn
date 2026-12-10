#include "xdyn/input/YamlPoint.hpp"

YamlPoint::YamlPoint() : name(""), frame("") {}

YamlPoint::YamlPoint(const YamlCoordinates& c) : YamlCoordinates(c), name(""), frame("") {}
