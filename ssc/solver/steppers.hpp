#pragma once

#include <vector>

#include <boost/numeric/odeint/stepper/euler.hpp>
#include <boost/numeric/odeint/stepper/runge_kutta4.hpp>
#include <boost/numeric/odeint/stepper/runge_kutta_cash_karp54.hpp>

namespace ssc {
namespace solver {
using EulerStepper = ::boost::numeric::odeint::euler<std::vector<double>>;
using RK4Stepper = ::boost::numeric::odeint::runge_kutta4<std::vector<double>>;
using RKCK = ::boost::numeric::odeint::runge_kutta_cash_karp54<std::vector<double>>;
}  // namespace solver
}  // namespace ssc
