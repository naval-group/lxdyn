#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator.hpp"

class stl_writerTest : public ::testing::Test {
protected:
    stl_writerTest();
    ssc::random_data_generator::DataGenerator a;
};
