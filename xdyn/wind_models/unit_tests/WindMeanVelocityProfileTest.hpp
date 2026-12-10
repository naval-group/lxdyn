#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator.hpp"

class WindMeanVelocityProfileTest : public ::testing::Test {
public:
    WindMeanVelocityProfileTest();
    ssc::random_data_generator::DataGenerator a;
};
