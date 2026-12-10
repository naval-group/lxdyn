#pragma once

#include <memory>
#include <vector>

#include "ssc/exception_handling/Exception.hpp"
#include "ssc/interpolation/LinearInterpolationVariableStep.hpp"

/**
 *
 * TwoDimensionalInterpolationVariableStepTest expected output
 */
namespace ssc {
namespace interpolation {
class TwoDimensionalInterpolationVariableStep {
public:
    TwoDimensionalInterpolationVariableStep() = default;
    TwoDimensionalInterpolationVariableStep(
        const std::vector<double>& x,
        const std::vector<double>& y,
        const std::vector<std::vector<double>>& M);
    double f(const double x0, const double y0);

private:
    std::vector<LinearInterpolationVariableStep> y_interpolators_for_each_x;
    std::vector<double> x;
};
}  // namespace interpolation
}  // namespace ssc
