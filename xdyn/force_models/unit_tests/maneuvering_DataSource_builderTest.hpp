#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class maneuvering_DataSource_builderTest : public ::testing::Test {
protected:
    maneuvering_DataSource_builderTest();
    ssc::random_data_generator::DataGenerator a;
};
