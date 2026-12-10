#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator.hpp"

class H5InterfaceTest : public ::testing::Test {
protected:
    H5InterfaceTest();
    ssc::random_data_generator::DataGenerator a;
};
