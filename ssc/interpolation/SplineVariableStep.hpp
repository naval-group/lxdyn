#pragma once

#include <memory>
#include <vector>

#include "ssc/exception_handling/Exception.hpp"
#include "ssc/interpolation/VariableStepInterpolation.hpp"

namespace ssc {
namespace interpolation {
class SplineVariableStepException : public ::ssc::exception_handling::Exception {
public:
    using Exception::Exception;
};

/**
 *  \ingroup interpolation
 *  \brief Performs a cubic spline interpolation for non-equidistant abscissae
 *  \section ex1 Example
 *  \snippet interpolation/unit_tests/src/SplineVariableStepTest.cpp SplineVariableStepTest example
 *  \section ex2 Expected output
 *  \snippet interpolation/unit_tests/src/SplineVariableStepTest.cpp SplineVariableStepTest expected
 * output
 */

class SplineVariableStep : public VariableStepInterpolation {
public:
    SplineVariableStep();
    SplineVariableStep(
        const std::vector<double>& x,
        const std::vector<double>& y,
        const bool allow_queries_outside_bounds = false);
    ~SplineVariableStep() override;
    SplineVariableStep(SplineVariableStep&&) noexcept;
    SplineVariableStep& operator=(SplineVariableStep&&) noexcept;

private:
    double get_f() const override;
    double get_df(const size_t derivative_order) const override;

    class Impl;
    std::unique_ptr<Impl> pimpl;
};
}  // namespace interpolation
}  // namespace ssc
