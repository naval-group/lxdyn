#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class TypeCoercionTest : public ::testing::Test {
protected:
    TypeCoercionTest();
    ssc::random_data_generator::DataGenerator a;
};
