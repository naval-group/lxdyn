/*
 * force_model_table.hpp
 */

#pragma once

#include <string>
#include <vector>

#include "xdyn/force_models/ForceModel.hpp"

using ForceModelFactory = ForcePtr (*)(
    const std::string& yaml,
    const std::string& body_name,
    const EnvironmentAndFrames& env);

/** \brief The factory of the force model named `name`, nullptr when none has that name */
ForceModelFactory find_force_model(const std::string& name);

std::vector<std::string> force_model_names();
