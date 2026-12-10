#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator.hpp"

class WaveNumberFunctorTest : public ::testing::Test {
protected:
    WaveNumberFunctorTest();
    ssc::random_data_generator::DataGenerator a;
};
