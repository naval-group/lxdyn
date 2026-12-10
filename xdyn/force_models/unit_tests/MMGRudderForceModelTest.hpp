#pragma once

#include <gtest/gtest.h>

#include "ssc/macros.hpp"
#include "ssc/random_data_generator/DataGenerator.hpp"

#include "xdyn/core/EnvironmentAndFrames.hpp"

class MMGRudderForceModelTest : public ::testing::Test {
protected:
    MMGRudderForceModelTest();
    EnvironmentAndFrames get_env();
    ssc::random_data_generator::DataGenerator a;
};
