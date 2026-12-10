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
class Simpson : public Integrator {
public:
    Simpson();
    explicit Simpson(const Function& f);
    ~Simpson() override;

private:
    class Impl;
    std::unique_ptr<Impl> pimpl;
    double integrate_impl(const Function& f, double a, double b, double eps = 1e-6) override;
};
}  // namespace integrate
}  // namespace ssc
