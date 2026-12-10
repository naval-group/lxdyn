#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class PIDControllerTest : public ::testing::Test {
protected:
    PIDControllerTest();
    ssc::random_data_generator::DataGenerator a;
    std::string pid_specific_yaml(
        const double Kp,
        const double Ki,
        const double Kd,
        const std::string& setpoint_name,
        const std::string& command_name);
};
