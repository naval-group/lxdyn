#include "ssc/numeric/unit_tests/inc/almost_equalTest.hpp"

#include <cmath>
#include <iomanip>
#include <limits>

#include "ssc/numeric/almost_equal.hpp"

almost_equalTest::almost_equalTest() : a(ssc::random_data_generator::DataGenerator(7214222)) {}

TEST_F(almost_equalTest, can_get_a_number_close_to_another)
{
    std::cout << std::setprecision(20);
    for (size_t i = 0; i < 10000; ++i) {
        const double x = a.random<double>().between(-1000, 1000);
        ASSERT_LT(x, one_ULP_more(x));
        ASSERT_LT(one_ULP_less(x), x);
        ASSERT_DOUBLE_EQ(x, one_ULP_less(x));
        ASSERT_DOUBLE_EQ(x, one_ULP_more(x));
    }
}

TEST_F(almost_equalTest, can_get_a_number_not_too_close_to_another)
{
    for (size_t i = 0; i < 10000; ++i) {
        const double x = a.random<double>().between(-1000, 1000);
        ASSERT_LT(x, five_ULP_more(x));
        ASSERT_LT(five_ULP_less(x), x);
    }
}

TEST_F(almost_equalTest, example)
{
    for (size_t i = 0; i < 10000; ++i) {
        const double x = a.random<double>().between(-1000, 1000);
        ASSERT_TRUE(almost_equal(x, x));
        ASSERT_TRUE(almost_equal(x, one_ULP_more(x)));
        ASSERT_DOUBLE_EQ(one_ULP_more(x), x);
        ASSERT_FALSE(almost_equal(five_ULP_more(x), x));
        ASSERT_DOUBLE_EQ(one_ULP_less(x), x);
        ASSERT_FALSE(almost_equal(five_ULP_less(x), x));
        ASSERT_TRUE(almost_equal(x, one_ULP_less(x)));
        ASSERT_FALSE(almost_equal(five_ULP_less(x), x));
    }
}

TEST_F(almost_equalTest, nan_equals_nothing_and_both_zeros_are_equal)
{
    const double nan = std::numeric_limits<double>::quiet_NaN();
    ASSERT_FALSE(almost_equal(nan, nan));
    ASSERT_FALSE(almost_equal(0.0, nan));
    ASSERT_TRUE(almost_equal(0.0, -0.0));
    ASSERT_TRUE(almost_equal(-0.0, one_ULP_more(0.0)));
    ASSERT_TRUE(almost_equal(1.0F, std::nextafter(1.0F, 2.0F)));
    ASSERT_FALSE(almost_equal(1.0F, 1.0F + 5 * std::numeric_limits<float>::epsilon()));
}

TEST_F(almost_equalTest, within_ulps_counts_representable_values_across_zero)
{
    double x = -2 * std::numeric_limits<double>::denorm_min();
    for (size_t i = 0; i < 32; ++i)
        x = one_ULP_more(x);
    ASSERT_TRUE(within_ulps(-2 * std::numeric_limits<double>::denorm_min(), x, 32));
    ASSERT_FALSE(within_ulps(-2 * std::numeric_limits<double>::denorm_min(), one_ULP_more(x), 32));
}

double almost_equalTest::one_ULP_less(const double x) const
{
    return nextafter(x, -std::numeric_limits<double>::max());
}

double almost_equalTest::one_ULP_more(const double x) const
{
    return nextafter(x, std::numeric_limits<double>::max());
}

double almost_equalTest::five_ULP_less(double x) const
{
    for (size_t i = 0; i < 5; ++i)
        x = one_ULP_less(x);
    return x;
}

double almost_equalTest::five_ULP_more(double x) const
{
    for (size_t i = 0; i < 5; ++i)
        x = one_ULP_more(x);
    return x;
}
