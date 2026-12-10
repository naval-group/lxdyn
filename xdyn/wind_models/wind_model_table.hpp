/*
 * wind_model_table.hpp
 */

#pragma once

#include <string>
#include <vector>

#include "xdyn/wind_models/WindModel.hpp"

using WindModelFactory = WindModelPtr (*)(const std::string& yaml);

/** The factory of the wind model named `name`, nullptr when none has that name */
WindModelFactory find_wind_model(const std::string& name);

std::vector<std::string> wind_model_names();
