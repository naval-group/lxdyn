#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class BurcherTest : public ::testing::Test {
protected:
    BurcherTest();
    ssc::random_data_generator::DataGenerator a;
};
