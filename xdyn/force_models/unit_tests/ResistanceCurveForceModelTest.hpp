#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class ResistanceCurveForceModelTest : public ::testing::Test {
protected:
    ResistanceCurveForceModelTest();
    ssc::random_data_generator::DataGenerator a;
};
