#pragma once

#include "ssc/kinematics/Wrench.hpp"

namespace ssc {
namespace kinematics {
/**
 *  Just like a Wrench, except reference frames aren't checked (faster).
 */
class UnsafeWrench : public Wrench {
public:
    UnsafeWrench() = default;
    explicit UnsafeWrench(const Point& P);
    UnsafeWrench(const Point& P, const Eigen::Vector3d& force, const Eigen::Vector3d& torque);
    explicit UnsafeWrench(const Wrench& rhs);

    UnsafeWrench operator+(const UnsafeWrench& rhs) const;
    UnsafeWrench operator-(const UnsafeWrench& rhs) const;
    UnsafeWrench& operator+=(const UnsafeWrench& rhs);
    UnsafeWrench& operator-=(const UnsafeWrench& rhs);
    UnsafeWrench& operator+=(const Wrench& rhs);
    UnsafeWrench& operator+=(const Wrench&& rhs);
    UnsafeWrench& operator-=(const Wrench& rhs);
};
}  // namespace kinematics
}  // namespace ssc
