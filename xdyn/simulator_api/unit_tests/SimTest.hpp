#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator.hpp"

#include "xdyn/mesh/GeometricTypes3d.hpp"

class SimTest : public ::testing::Test {
protected:
    SimTest();
    ssc::random_data_generator::DataGenerator a;
    const VectorOfVectorOfPoints& test_ship_stl;
};
