#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator.hpp"

class AiryTest : public ::testing::Test {
protected:
    AiryTest();
    ssc::random_data_generator::DataGenerator a;
};
