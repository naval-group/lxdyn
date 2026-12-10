#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator.hpp"

class update_kinematicsTests : public ::testing::Test {
protected:
    update_kinematicsTests();
    ssc::random_data_generator::DataGenerator a;
};
