#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

#include "xdyn/core/Sim.hpp"

class ResultantForceComputerTest : public ::testing::Test {
protected:
    ResultantForceComputerTest();
    ssc::random_data_generator::DataGenerator a;
    Sim& sim;
};
