#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class TrapezoidalIntegrationTest : public ::testing::Test {
protected:
    TrapezoidalIntegrationTest();
    ssc::random_data_generator::DataGenerator a;
};
