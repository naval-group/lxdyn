#pragma once

#include "ssc/pimpl_idiom/generic_pimpl.hpp"

/**
 *  Calculates the integral of function defined by (x,y) pairs.
 *  This class calculates the sum (integral) of a variable
over time. Unlike the other classes in the same module (Simpson, Quadpack,
etc.), it allows adding points to the function being integrated. The
function is not defined analytically but by (x,y) pairs. The integration
scheme is trapezoidal integration.
 */
namespace ssc {
namespace integrate {
class Cumulate {
public:
    Cumulate();
    ~Cumulate();
    void add(const double x, const double y);
    double integrate(const double a, const double b);

private:
    class Impl;
    Pimpl<Impl> pimpl;
};
}  // namespace integrate
}  // namespace ssc
