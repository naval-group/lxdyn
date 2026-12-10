#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class HDBParserTest : public ::testing::Test {
protected:
    HDBParserTest();
    ssc::random_data_generator::DataGenerator a;
};
