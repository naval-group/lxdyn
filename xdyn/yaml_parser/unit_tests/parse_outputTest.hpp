#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class parse_outputTest : public ::testing::Test {
protected:
    parse_outputTest();
    ssc::random_data_generator::DataGenerator a;
};
