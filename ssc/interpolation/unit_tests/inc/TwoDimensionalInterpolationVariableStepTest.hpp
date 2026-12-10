#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class TwoDimensionalInterpolationVariableStepTest : public ::testing::Test {
protected:
    TwoDimensionalInterpolationVariableStepTest();
    ssc::random_data_generator::DataGenerator a;
};
