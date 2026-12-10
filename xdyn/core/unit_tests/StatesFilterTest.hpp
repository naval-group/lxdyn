#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator.hpp"

class StatesFilterTest : public ::testing::Test {
protected:
    StatesFilterTest();
    ssc::random_data_generator::DataGenerator a;
};
