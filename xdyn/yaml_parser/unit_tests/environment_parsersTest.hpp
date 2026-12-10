#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator.hpp"

#include "xdyn/input/YamlWaveModelInput.hpp"

class environment_parsersTest : public ::testing::Test {
protected:
    environment_parsersTest();
    ssc::random_data_generator::DataGenerator a;
    const YamlWaveModel& yaml;
};

class environment_parsers_from_list_of_rays_Test : public ::testing::Test {
protected:
    environment_parsers_from_list_of_rays_Test();
    ssc::random_data_generator::DataGenerator a;
    const YamlWaveModel& yaml;
};

class environment_parsers_from_external_list_of_rays_Test : public ::testing::Test {};
