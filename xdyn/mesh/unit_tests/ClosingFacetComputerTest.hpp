#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class ClosingFacetComputerTest : public ::testing::Test {
protected:
    ClosingFacetComputerTest();
    ssc::random_data_generator::DataGenerator a;
};
