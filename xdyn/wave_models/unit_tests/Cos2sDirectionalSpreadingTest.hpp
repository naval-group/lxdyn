#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator.hpp"

class Cos2sDirectionalSpreadingTest : public ::testing::Test {
protected:
    Cos2sDirectionalSpreadingTest();
    ssc::random_data_generator::DataGenerator a;
};
