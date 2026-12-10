#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class SimpsonTest : public ::testing::Test {
protected:
    SimpsonTest();
    ssc::random_data_generator::DataGenerator a;
};
