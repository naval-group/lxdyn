#pragma once

#include "ssc/data_source.hpp"

#include "xdyn/force_models/ManeuveringInternal.hpp"

namespace maneuvering {
void build_ds(
    ssc::data_source::DataSource& ds,
    const std::map<std::string, NodePtr>& nodes,
    const std::map<std::string, double>& commands = std::map<std::string, double>());
}
