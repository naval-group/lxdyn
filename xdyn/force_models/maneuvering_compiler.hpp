#pragma once

#include "xdyn/force_models/ManeuveringInternal.hpp"

namespace maneuvering {
NodePtr compile(const std::string& expression, const YamlRotation& rot);
std::string print(const std::string& expression);
double get_Tmax(const NodePtr& node);
}  // namespace maneuvering
