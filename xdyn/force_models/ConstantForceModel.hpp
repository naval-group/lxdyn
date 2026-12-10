/*
 * ConstantForceModel.hpp
 *
 *  Created on: Sep 7, 2018
 *      Author: cady
 */

#pragma once

#include "xdyn/core/EnvironmentAndFrames.hpp"
#include "xdyn/force_models/ForceModel.hpp"

class ConstantForceModel : public ForceModel {
public:
    struct Input {
        std::string frame;
        double x{};
        double y{};
        double z{};
        double X{};
        double Y{};
        double Z{};
        double K{};
        double M{};
        double N{};
    };

    ConstantForceModel(
        const Input& input,
        const std::string& body_name,
        const EnvironmentAndFrames& env);
    Wrench get_force(
        const BodyStates& states,
        const double t,
        const EnvironmentAndFrames& env,
        const std::map<std::string, double>& commands) const override;
    static Input parse(const std::string& yaml);
    static std::string model_name();

private:
    ConstantForceModel();
    Eigen::Matrix<double, 3, 1> force;
    Eigen::Matrix<double, 3, 1> torque;
};
