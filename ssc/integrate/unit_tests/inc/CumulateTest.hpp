#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class CumulateTest : public ::testing::Test {
protected:
    CumulateTest();
    ssc::random_data_generator::DataGenerator a;
};
