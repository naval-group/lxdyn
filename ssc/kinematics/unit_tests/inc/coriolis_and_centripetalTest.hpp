#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class coriolis_and_centripetalTest : public ::testing::Test {
protected:
    coriolis_and_centripetalTest();
    ssc::random_data_generator::DataGenerator a;
};
