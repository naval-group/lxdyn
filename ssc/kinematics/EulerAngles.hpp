#pragma once

namespace ssc {
namespace kinematics {
/**
 *  \brief
 *  \details
 *  \ingroup
 *  \section ex1 Example
 *  \snippet kinematics/unit_tests/src/EulerAnglesTest.cpp EulerAnglesTest example
 *  \section ex2 Expected output
 *  \snippet kinematics/unit_tests/src/EulerAnglesTest.cpp EulerAnglesTest expected output
 */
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
