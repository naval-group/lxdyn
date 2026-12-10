#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class TextFileReaderTest : public ::testing::Test {
protected:
    TextFileReaderTest();
    ssc::random_data_generator::DataGenerator a;
};
