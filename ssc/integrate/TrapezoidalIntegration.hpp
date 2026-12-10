#pragma once

#include <memory>

#include "ssc/integrate/Integrator.hpp"

/**
 *  This class was created to
 *  It has the following responsibilities:
 *  - Resp. 1 ...
 */
namespace ssc {
namespace integrate {
class TrapezoidalIntegration : public Integrator {
public:
    TrapezoidalIntegration();
    explicit TrapezoidalIntegration(const Function& f);
    ~TrapezoidalIntegration() override;
    double integrate_n_steps(double a, double b, size_t n) const;

private:
    double integrate_impl(const Function& f, double a, double b, double eps = 1e-6) override;
    class Impl;
    std::unique_ptr<Impl> pimpl;
};
}  // namespace integrate
}  // namespace ssc
