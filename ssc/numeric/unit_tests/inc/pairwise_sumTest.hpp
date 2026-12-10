#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class pairwise_sumTest : public ::testing::Test {
protected:
    pairwise_sumTest();
    ssc::random_data_generator::DataGenerator a;
};
