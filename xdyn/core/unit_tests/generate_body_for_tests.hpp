#pragma once

#include <string>

#include "xdyn/core/Body.hpp"
#include "xdyn/mesh/GeometricTypes3d.hpp"

BodyPtr get_body(const std::string& names);
BodyPtr get_body(const std::string& name, const VectorOfVectorOfPoints& points);
