#include "ssc/numeric/almost_equal.hpp"

#include <cmath>
#include <cstdint>
#include <cstring>

namespace {
// Sign-and-magnitude bits mapped onto an unsigned scale, where +0 and -0 meet.
template <class Bits, class Float>
Bits biased(const Float x)
{
    Bits bits;
    std::memcpy(&bits, &x, sizeof bits);
    constexpr Bits sign = Bits{1} << (8 * sizeof(Bits) - 1);
    return (bits & sign) ? ~bits + 1 : bits | sign;
}

template <class Bits, class Float>
bool ulps_apart_at_most(const Float a, const Float b, const Bits max_ulps)
{
    if (std::isnan(a) or std::isnan(b))
        return false;
    const Bits x = biased<Bits>(a);
    const Bits y = biased<Bits>(b);
    return (x > y ? x - y : y - x) <= max_ulps;
}
}  // namespace

bool within_ulps(const double a, const double b, const std::uint64_t max_ulps)
{
    return ulps_apart_at_most<std::uint64_t>(a, b, max_ulps);
}

template <>
bool almost_equal(const double& t1, const double& t2, const double eps)
{
    if (eps > 0)
        return fabs(t1 - t2) < eps;
    // GoogleTest's EXPECT_DOUBLE_EQ rule.
    return within_ulps(t1, t2, 4);
}

template <>
bool almost_equal(const float& t1, const float& t2, const double eps)
{
    if (eps > 0)
        return fabs(t1 - t2) < eps;
    return ulps_apart_at_most<std::uint32_t>(t1, t2, 4);
}
template <>
bool almost_equal(const int& t1, const int& t2, const double)
{
    return t1 == t2;
}

template <>
bool almost_equal(const size_t& t1, const size_t& t2, const double)
{
    return t1 == t2;
}

template <>
bool almost_equal(const std::string& t1, const std::string& t2, const double)
{
    return t1 == t2;
}

template <>
bool almost_equal(const std::vector<double>& t1, const std::vector<double>& t2, const double eps)
{
    const size_t n = t1.size();
    if (t2.size() != n)
        return false;
    for (size_t i = 0; i < n; ++i) {
        if (not(almost_equal(t1[i], t2[i], eps)))
            return false;
    }
    return true;
}
