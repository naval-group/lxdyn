/*
 * wave_model_table.hpp
 */

#pragma once

#include <string>
#include <vector>

#include "xdyn/wave_models/SurfaceElevationInterface.hpp"

using SurfaceElevationFactory = SurfaceElevationPtr (*)(const std::string& yaml);

/** The factory of the free surface named `name`, nullptr when none has that name */
SurfaceElevationFactory find_surface_elevation(const std::string& name);

std::vector<std::string> surface_elevation_names();
