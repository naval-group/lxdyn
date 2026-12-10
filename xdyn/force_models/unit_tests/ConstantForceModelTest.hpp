#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

#include "xdyn/force_models/ConstantForceModel.hpp"

class ConstantForceModelTest : public ::testing::Test {
protected:
    ConstantForceModelTest();
    ssc::random_data_generator::DataGenerator a;
    BodyStates get_states(
        const double phi,
        const double theta,
        const double psi,
        EnvironmentAndFrames& env) const;
    ConstantForceModel get_constant_force(EnvironmentAndFrames& env) const;
    EnvironmentAndFrames get_env() const;
    BodyPtr get_body(const std::string& name) const;
};
