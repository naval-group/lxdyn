#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator.hpp"

#include "xdyn/core/Body.hpp"

class BodyBuilderTest : public ::testing::Test {
public:
    static BodyPtr build_body(const size_t idx = 0);
    static BodyPtr build_body_with_filtered_states();

protected:
    BodyBuilderTest();
    ssc::random_data_generator::DataGenerator a;
    const BodyPtr& body;
};
