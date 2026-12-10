#pragma once

#include <cstddef>

namespace ssc {
namespace interpolation {
/**
 *  Responsibility
 *
 */
class Interpolator {
public:
    virtual ~Interpolator() = default;
    virtual double f(const double x0);
    double df(const double x0, const size_t derivative_order = 1);

protected:
    virtual double get_f() const = 0;
    virtual double get_df(const size_t derivative_order) const = 0;
    virtual void update_coefficients_if_necessary(const double x0) = 0;
};
}  // namespace interpolation
}  // namespace ssc
