#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

#include "xdyn/core/Body.hpp"

class BodyTest : public ::testing::Test {
protected:
    BodyTest();
    ssc::random_data_generator::DataGenerator a;
    const BodyPtr& body;
};
