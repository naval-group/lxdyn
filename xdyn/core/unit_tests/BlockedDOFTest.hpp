#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class BlockedDOFTest : public ::testing::Test {
protected:
    BlockedDOFTest();
    ssc::random_data_generator::DataGenerator a;
};
