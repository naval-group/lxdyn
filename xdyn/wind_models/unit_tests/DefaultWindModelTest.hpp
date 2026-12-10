#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator.hpp"

class DefaultWindModelTest : public ::testing::Test {
protected:
    DefaultWindModelTest();
    ssc::random_data_generator::DataGenerator a;
};
