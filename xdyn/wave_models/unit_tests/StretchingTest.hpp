#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator.hpp"

class StretchingTest : public ::testing::Test {
protected:
    StretchingTest();
    ssc::random_data_generator::DataGenerator a;
};
