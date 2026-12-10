#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class FilonTest : public ::testing::Test {
protected:
    FilonTest();
    ssc::random_data_generator::DataGenerator a;
};
