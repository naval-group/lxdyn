#pragma once

#include <yaml-cpp/yaml.h>

#include "xdyn/input/YamlController.hpp"

/**  Parses the controllers for use by controlled forces.
 */
std::vector<YamlController> parse_controller_yaml(
    const std::string& yaml  //!< YAML data
);

void operator>>(const YAML::Node& node, YamlController& c);
