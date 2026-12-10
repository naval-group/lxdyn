#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

#include "xdyn/core/EnvironmentAndFrames.hpp"

class MMGPropellerForceModelTest : public ::testing::Test {
protected:
    MMGPropellerForceModelTest();
    ssc::random_data_generator::DataGenerator a;
    EnvironmentAndFrames get_env();
};
