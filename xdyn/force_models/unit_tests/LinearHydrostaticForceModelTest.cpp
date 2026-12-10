#include "xdyn/force_models/unit_tests/LinearHydrostaticForceModelTest.hpp"

#include <cmath>

#include <gmock/gmock.h>

#include "xdyn/core/unit_tests/test_data.hpp"
#include "xdyn/force_models/LinearHydrostaticForceModel.hpp"
#define PI M_PI

using namespace testing;  // So we can use 'ElementsAre' unqualified

LinearHydrostaticForceModelTest::LinearHydrostaticForceModelTest()
    : a(ssc::random_data_generator::DataGenerator(8615615))
{
}

TEST_F(LinearHydrostaticForceModelTest, parser_test)
{
    const auto input =
        LinearHydrostaticForceModel::parse(test_data::read("yaml/linear_hydrostatics.yml"));
    ASSERT_DOUBLE_EQ(-2, input.z_eq);
    ASSERT_DOUBLE_EQ(1 * PI / 180., input.theta_eq);
    ASSERT_DOUBLE_EQ(-3 * PI / 180., input.phi_eq);
    ASSERT_THAT(input.K1, ElementsAre(1, 0, 0));
    ASSERT_THAT(input.K2, ElementsAre(0, 1, 0));
    ASSERT_THAT(input.K3, ElementsAre(0, 0, 1));
}
