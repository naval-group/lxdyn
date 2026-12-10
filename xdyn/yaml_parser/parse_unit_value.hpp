#pragma once

#include <vector>

#include <yaml-cpp/yaml.h>

namespace xdyn {
namespace yaml_parser {
void parse_uv(const YAML::Node& node, double& d);
void parse_uv(const YAML::Node& node, std::vector<double>& d);
}  // namespace yaml_parser
}  // namespace xdyn
