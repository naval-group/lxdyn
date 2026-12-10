#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator.hpp"

class DiracSpectralDensityTest : public ::testing::Test {
protected:
    DiracSpectralDensityTest();
    ssc::random_data_generator::DataGenerator a;
};
