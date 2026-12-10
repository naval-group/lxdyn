#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class maneuvering_compilerTest : public ::testing::Test {
protected:
    maneuvering_compilerTest();
    ssc::random_data_generator::DataGenerator a;
};
