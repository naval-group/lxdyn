#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class gz_newton_raphsonTest : public ::testing::Test {
protected:
    gz_newton_raphsonTest();
    ssc::random_data_generator::DataGenerator a;
};
