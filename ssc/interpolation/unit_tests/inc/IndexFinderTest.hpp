#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class IndexFinderTest : public ::testing::Test {
protected:
    IndexFinderTest();
    ssc::random_data_generator::DataGenerator a;
};
