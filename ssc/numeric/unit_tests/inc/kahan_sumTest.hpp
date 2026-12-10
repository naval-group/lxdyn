#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class kahan_sumTest : public ::testing::Test {
protected:
    kahan_sumTest();
    ssc::random_data_generator::DataGenerator a;
};
