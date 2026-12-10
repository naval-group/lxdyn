#pragma once

struct EnvironmentAndFrames;

/** \brief
 *  \details
 *  \addtogroup model_wrappers
 *  \ingroup model_wrappers
 *  \section ex1 Example
 *  \snippet model_wrappers/unit_tests/LinearDampingForceModelTest.cpp LinearDampingForceModelTest
 * example
 *  \section ex2 Expected output
 *  \snippet model_wrappers/unit_tests/LinearDampingForceModelTest.cpp LinearDampingForceModelTest
 * expected output
 */
#include "xdyn/force_models/DampingForceModel.hpp"

class LinearDampingForceModel : public DampingForceModel {
public:
    using Input = Eigen::Matrix<double, 6, 6>;
    LinearDampingForceModel(
        const Input& D,
        const std::string& body_name,
        const EnvironmentAndFrames& env);
    static Input parse(const std::string& yaml);
    static std::string model_name();

private:
    LinearDampingForceModel();
    Eigen::Matrix<double, 6, 1> get_force_and_torque(
        const Eigen::Matrix<double, 6, 6>& D,
        const Eigen::Matrix<double, 6, 1>& W) const override;
};
