#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class low_level_hdb_parserTest : public ::testing::Test {
protected:
    low_level_hdb_parserTest();
    ssc::random_data_generator::DataGenerator a;
};
