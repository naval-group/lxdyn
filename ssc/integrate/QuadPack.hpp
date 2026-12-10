#pragma once

#include "ssc/integrate/Integrator.hpp"

/**
 *  Responsibility
 *
 */
namespace ssc {
namespace integrate {
class QuadPack : public Integrator {
public:
    QuadPack() = default;
    explicit QuadPack(const Function& f_);
    double op(double* x);

protected:
    void throw_any_errors(const int error_code) const;
};

template <typename T>
double integrand(void* obj, double* x)
{
    T* qpi = (T*)(obj);
    const double ret = qpi->op(x);
    return ret;
}
}  // namespace integrate
}  // namespace ssc
