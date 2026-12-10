#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class SimpleStationKeepingControllerTest : public ::testing::Test {
protected:
    SimpleStationKeepingControllerTest();
    ssc::random_data_generator::DataGenerator a;
};
