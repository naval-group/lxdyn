#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class CSVFileReaderTest : public ::testing::Test {
protected:
    CSVFileReaderTest();
    ssc::random_data_generator::DataGenerator a;
};
