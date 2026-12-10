#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator.hpp"

class JonswapSpectrumTest : public ::testing::Test {
protected:
    JonswapSpectrumTest();
    ssc::random_data_generator::DataGenerator a;
};
