#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator.hpp"

#include "xdyn/core/EnvironmentAndFrames.hpp"
#include "xdyn/mesh/GeometricTypes3d.hpp"

class HydrostaticForceModelTest : public ::testing::Test {
protected:
    HydrostaticForceModelTest();
    EnvironmentAndFrames get_environment_and_frames() const;
    VectorOfVectorOfPoints get_points() const;
    ssc::random_data_generator::DataGenerator a;
};
