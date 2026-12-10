#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class RectangleTest : public ::testing::Test {
protected:
    RectangleTest();
    ssc::random_data_generator::DataGenerator a;
};
