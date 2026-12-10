#pragma once

#include <memory>
#include <vector>

#include "ssc/interpolation/ConstantStepInterpolator.hpp"

namespace ssc {
namespace interpolation {
/**
 *  This class was created to
 *  It has the following responsibilities:
 *  - Resp. 1 ...
 * LinearInterpolationVariableStepTest expected output
 */
class LinearInterpolationVariableStep : public ConstantStepInterpolator {
public:
    LinearInterpolationVariableStep(const std::vector<double>& x, const std::vector<double>& y);

private:
    LinearInterpolationVariableStep();
    void compute_coefficients_for_ith_interval(const double x0, const size_t i) override;
    double get_f() const override;
    double get_df(const size_t derivative_order) const override;
    void find_index_of_interval_containing(const double val) override;
    class LinearInterpolationVariableStepImpl;
    std::shared_ptr<LinearInterpolationVariableStepImpl> pimpl;
};
}  // namespace interpolation
}  // namespace ssc
