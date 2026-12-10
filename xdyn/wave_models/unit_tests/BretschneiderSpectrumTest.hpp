#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator.hpp"

class BretschneiderSpectrumTest : public ::testing::Test {
protected:
    BretschneiderSpectrumTest();
    ssc::random_data_generator::DataGenerator a;
};
