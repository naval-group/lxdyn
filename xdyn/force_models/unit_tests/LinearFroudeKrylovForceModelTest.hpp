#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class LinearFroudeKrylovForceModelTest : public ::testing::Test {
protected:
    LinearFroudeKrylovForceModelTest();
    double small_relative_error(const double val) const;
    ssc::random_data_generator::DataGenerator a;
};
