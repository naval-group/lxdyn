#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class SplineVariableStepTest : public ::testing::Test {
protected:
    SplineVariableStepTest();
    ssc::random_data_generator::DataGenerator a;
};
