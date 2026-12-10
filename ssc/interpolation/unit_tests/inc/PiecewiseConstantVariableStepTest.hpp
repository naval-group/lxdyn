#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class PiecewiseConstantVariableStepTest : public ::testing::Test {
protected:
    PiecewiseConstantVariableStepTest();
    ssc::random_data_generator::DataGenerator a;
};
