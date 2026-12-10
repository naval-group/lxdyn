/*
 * SimpleHeadingKeepingController.hpp
 *
 *  Created on: Jan 15, 2015
 *      Author: cady
 */

#pragma once

#include "xdyn/force_models/ForceModel.hpp"

class SimpleHeadingKeepingController : public ForceModel {
public:
    struct Input {
        std::string name;
        double ksi{0};
        double Tp{0};
    };
    static Input parse(const std::string& yaml);
    static std::string model_name();

    SimpleHeadingKeepingController(
        const Input& input,
        const std::string& body_name,
        const EnvironmentAndFrames& env);
    Wrench get_force(
        const BodyStates& states,
        const double t,
        const EnvironmentAndFrames& env,
        const std::map<std::string, double>& commands) const override;

private:
    SimpleHeadingKeepingController();
    double ksi;
    double omega0;
    YamlRotation rotation_convention;
};
