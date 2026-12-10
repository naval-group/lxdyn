#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator.hpp"

#include "xdyn/mesh/GeometricTypes3d.hpp"

class mesh_manipulationsTest : public ::testing::Test {
protected:
    mesh_manipulationsTest();

    Matrix3x get_rectangle(const double w, const double h) const;
    ssc::random_data_generator::DataGenerator a;
};
