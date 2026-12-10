#pragma once

#include <memory>

#include <gtest/gtest.h>

#include "ssc/macros.hpp"
#include "ssc/random_data_generator/DataGenerator.hpp"

#include "xdyn/core/Body.hpp"
#include "xdyn/force_models/unit_tests/HDBParserForTests.hpp"
#include "xdyn/input/YamlRadiationDamping.hpp"

class RadiationDampingForceModelTest : public ::testing::Test {
protected:
    RadiationDampingForceModelTest();
    std::shared_ptr<HDBParser> get_hdb_data(
        const YamlRadiationDamping& yaml,
        const bool only_diagonal_terms = true) const;
    YamlRadiationDamping get_yaml_data(const bool show_debug) const;

    ssc::random_data_generator::DataGenerator a;
};
