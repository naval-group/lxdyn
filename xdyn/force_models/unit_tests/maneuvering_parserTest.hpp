#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class maneuvering_parserTest : public ::testing::Test {
protected:
    maneuvering_parserTest();
    ssc::random_data_generator::DataGenerator a;
};
