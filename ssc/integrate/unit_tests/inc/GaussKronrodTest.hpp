#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class GaussKronrodTest : public ::testing::Test {
protected:
    GaussKronrodTest();
    ssc::random_data_generator::DataGenerator a;
};
