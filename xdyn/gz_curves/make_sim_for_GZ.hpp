#pragma once

#include "xdyn/core/Sim.hpp"

namespace GZ {
Sim make_sim(const std::string& yaml, const std::string& stl);
}
