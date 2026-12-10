#pragma once

#include <vector>

#include "xdyn/core/StateLayout.hpp"

struct YamlBody;
struct YamlRotation;

StateType get_initial_states(const YamlRotation& convention, const std::vector<YamlBody>& bodies);
