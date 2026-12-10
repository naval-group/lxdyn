#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class ObserverTests : public ::testing::Test {
protected:
    ObserverTests();
    ssc::random_data_generator::DataGenerator a;
};
