#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class DataSourceTest : public ::testing::Test {
protected:
    DataSourceTest();
    ~DataSourceTest() override;
    ssc::random_data_generator::DataGenerator a;
};
