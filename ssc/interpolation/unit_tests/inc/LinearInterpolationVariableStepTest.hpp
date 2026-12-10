#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class LinearInterpolationVariableStepTest : public ::testing::Test {
protected:
    LinearInterpolationVariableStepTest();

    ssc::random_data_generator::DataGenerator a;
};
