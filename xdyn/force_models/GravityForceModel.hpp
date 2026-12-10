/*
 * GravityForceModel.hpp
 *
 *  Created on: Jun 17, 2014
 *      Author: cady
 */

#pragma once

#include "ssc/kinematics.hpp"

#include "xdyn/force_models/ForceModel.hpp"

class Body;
struct EnvironmentAndFrames;

class GravityForceModel : public ForceModel {
public:
    GravityForceModel(const std::string& body_name, const EnvironmentAndFrames& env);
    Wrench get_force(
        const BodyStates& states,
        const double t,
        const EnvironmentAndFrames& env,
        const std::map<std::string, double>& commands) const override;
    double potential_energy(const BodyStates& states, const std::vector<double>& x) const;
    static std::string model_name();

private:
    GravityForceModel();
    explicit GravityForceModel(const double g);
    double g;
    ssc::kinematics::KinematicsPtr k;
};
