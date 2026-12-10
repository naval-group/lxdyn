#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class ForceModelTest : public ::testing::Test {
protected:
    ForceModelTest();
    ssc::random_data_generator::DataGenerator a;
};
