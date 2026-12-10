#pragma once

#include <yaml-cpp/yaml.h>

#include "xdyn/input/YamlTimeSeries.hpp"

/**  Parses the commands for use by controlled forces.
 */
std::vector<YamlTimeSeries> parse_command_yaml(
    const std::string& yaml  //!< YAML data
);

/**  Parses the setpoints for use by the controllers (for controlled forces).
 */
std::vector<YamlTimeSeries> parse_setpoint_yaml(
    const std::string& yaml  //!< YAML data
);

void operator>>(const YAML::Node& node, YamlTimeSeries& c);
