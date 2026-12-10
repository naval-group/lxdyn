#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator.hpp"

class discretizeTest : public ::testing::Test {
protected:
    discretizeTest();
    std::vector<double> random_increasing_vector_of_size(const size_t n) const;
    ssc::random_data_generator::DataGenerator a;
};
