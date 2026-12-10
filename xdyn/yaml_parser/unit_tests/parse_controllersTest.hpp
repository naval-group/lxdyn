#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class parse_controllersTest : public ::testing::Test {
protected:
    parse_controllersTest();
    ssc::random_data_generator::DataGenerator a;
};
