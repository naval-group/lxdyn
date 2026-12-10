/*
 * SimpleStationKeepingController.hpp
 *
 *  Created on: Jan 29, 2015
 *      Author: cady
 */

#pragma once

#include "xdyn/force_models/ForceModel.hpp"

class SimpleStationKeepingController : public ForceModel {
public:
    struct Input {
        std::string name;
        double ksi_x{0.0};
        double T_x{0.0};
        double ksi_y{0.0};
        double T_y{0.0};
        double ksi_psi{0.0};
        double T_psi{0.0};
    };
    static Input parse(const std::string& yaml);
    static std::string model_name();

    SimpleStationKeepingController(
        const Input& input,
        const std::string& body_name,
        const EnvironmentAndFrames& env);
    Wrench get_force(
        const BodyStates& states,
        const double t,
        const EnvironmentAndFrames& env,
        const std::map<std::string, double>& commands) const override;

private:
    SimpleStationKeepingController();
    double ksi_x;
    double omega_x;
    double ksi_y;
    double omega_y;
    double ksi_psi;
    double omega_psi;
    YamlRotation rotation_convention;
};
