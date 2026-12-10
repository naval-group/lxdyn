#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class HistoryTest : public ::testing::Test {
protected:
    HistoryTest();
    ssc::random_data_generator::DataGenerator a;
};
