#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class LinearDampingForceModelTest : public ::testing::Test {
protected:
    LinearDampingForceModelTest();
    ssc::random_data_generator::DataGenerator a;
};
