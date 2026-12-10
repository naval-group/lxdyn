#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class SignalContainerTest : public ::testing::Test {
protected:
    SignalContainerTest();
    ssc::random_data_generator::DataGenerator a;
};
