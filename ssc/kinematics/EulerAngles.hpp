#pragma once

namespace ssc {
namespace kinematics {
class EulerAngles {
public:
    EulerAngles();
    EulerAngles(const double phi, const double theta, const double psi);
    double phi;
    double theta;
    double psi;
};
}  // namespace kinematics
}  // namespace ssc
