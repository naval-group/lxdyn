#pragma once

#include "ssc/integrate/Integrator.hpp"

namespace ssc {
namespace integrate {
class Rectangle : public Integrator {
public:
    Rectangle() = default;
    explicit Rectangle(const Function& f);

private:
    double integrate_impl(const Function& f, double a, double b, double eps = 1e-6) override;
};
}  // namespace integrate
}  // namespace ssc
