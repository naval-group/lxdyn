#pragma once

#include <memory>

#include <gtest/gtest.h>

#include "ssc/macros.hpp"
#include "ssc/random_data_generator/DataGenerator.hpp"

#include "xdyn/core/EnvironmentAndFrames.hpp"
#include "xdyn/mesh/GeometricTypes3d.hpp"
#include "xdyn/wave_models/WaveModel.hpp"

class FroudeKrylovForceModelTest : public ::testing::Test {
protected:
    FroudeKrylovForceModelTest();
    VectorOfVectorOfPoints get_points() const;
    std::shared_ptr<WaveModel> get_wave_model() const;
    ssc::random_data_generator::DataGenerator a;
};
