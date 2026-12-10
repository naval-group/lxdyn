/*
 * read_added_mass.hpp
 */

#pragma once

#include "xdyn/input/YamlDynamics6x6Matrix.hpp"

/** `added_mass` as six rows, read from the HDB or Precal file it names if it names one */
YamlDynamics6x6Matrix read_added_mass(const YamlDynamics6x6Matrix& added_mass);
