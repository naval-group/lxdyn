/*
 * wave_mesh.hpp
 */

#pragma once

#include <utility>

#include "ssc/kinematics.hpp"

struct YamlWaveOutput;

/** The points at which the wave elevation is written out */
ssc::kinematics::PointMatrixPtr make_wave_mesh(const YamlWaveOutput& output);

/** (nx, ny) of make_wave_mesh, 1 along an axis whose extent is zero */
std::pair<std::size_t, std::size_t> wave_mesh_size(const YamlWaveOutput& output);
