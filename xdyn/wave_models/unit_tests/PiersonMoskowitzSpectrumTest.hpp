#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator.hpp"

class PiersonMoskowitzSpectrumTest : public ::testing::Test {
protected:
    PiersonMoskowitzSpectrumTest();
    ssc::random_data_generator::DataGenerator a;
};
