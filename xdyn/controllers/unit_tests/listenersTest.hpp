#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class listenersTest : public ::testing::Test {
protected:
    listenersTest();
    ssc::random_data_generator::DataGenerator a;
};
