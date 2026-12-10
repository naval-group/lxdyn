#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

#include "xdyn/controllers/TempFile.hpp"

class CSVControllerTest : public ::testing::Test {
protected:
    CSVControllerTest();
    std::string test_yaml() const;
    TempFile csv;
    ssc::random_data_generator::DataGenerator a;
};
