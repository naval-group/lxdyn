#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator.hpp"

class DiracDirectionalSpreadingTest : public ::testing::Test {
protected:
    DiracDirectionalSpreadingTest();
    ssc::random_data_generator::DataGenerator a;
};
