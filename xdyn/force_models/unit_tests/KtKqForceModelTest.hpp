#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class KtKqForceModelTest : public ::testing::Test {
protected:
    KtKqForceModelTest();
    ssc::random_data_generator::DataGenerator a;
};
