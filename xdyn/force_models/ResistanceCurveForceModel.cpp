/*
 * ResistanceCurveForceModel.cpp
 *
 *  Created on: Oct 24, 2014
 *      Author: cady
 */

#include "xdyn/force_models/ResistanceCurveForceModel.hpp"

#include <sstream>

#include "ssc/interpolation.hpp"

#include "xdyn/core/Body.hpp"
#include "xdyn/exceptions/Diagnostic.hpp"
#include "xdyn/yaml_parser/parse_unit_value.hpp"

std::string ResistanceCurveForceModel::model_name()
{
    return "resistance curve";
}

class ResistanceCurveForceModel::Impl {
public:
    explicit Impl(const Input& data)
        : S(data.Va, data.R, /*allow queries outside bounds*/ true)
        , vmin(data.Va.front())
        , vmax(data.Va.back())
    {
    }

    double get_resistance(const double Va)
    {
        if (Va < vmin or Va > vmax) {
            std::stringstream ss;
            ss << "tabulated from " << vmin << " m/s to " << vmax
               << " m/s, but received Va = " << Va << " m/s";
            xdyn::warn("resistance curve", ss.str());
        }
        return S.f(Va);
    }

private:
    Impl();
    ssc::interpolation::SplineVariableStep S;
    double vmin;
    double vmax;
};

ResistanceCurveForceModel::ResistanceCurveForceModel(
    const Input& data,
    const std::string& body_name,
    const EnvironmentAndFrames& env)
    : ForceModel(model_name(), {}, body_name, env), pimpl(new Impl(data))
{
}

ResistanceCurveForceModel::~ResistanceCurveForceModel() = default;

ResistanceCurveForceModel::Input ResistanceCurveForceModel::parse(const std::string& yaml)
{
    YAML::Node node = YAML::Load(yaml);
    Input ret;
    xdyn::yaml_parser::parse_uv(node["speed"], ret.Va);
    xdyn::yaml_parser::parse_uv(node["resistance"], ret.R);
    return ret;
}

Wrench ResistanceCurveForceModel::get_force(
    const BodyStates& states,
    const double t,
    const EnvironmentAndFrames& env,
    const std::map<std::string, double>&) const
{
    ssc::kinematics::Vector6d tau = ssc::kinematics::Vector6d::Zero();
    const auto filtered = states.get_filtered_states();
    // Resistance follows the speed through the water, not over the ground
    const Eigen::Vector3d current_in_body =
        states.get_rot_from_ned_to_body().transpose() *
        env.get_UWCurrent(Eigen::Vector3d(states.x(), states.y(), states.z()), t);
    tau(0) = -pimpl->get_resistance(filtered.u - current_in_body(0));
    return Wrench(states.hydrodynamic_forces_calculation_point, body_name, tau);
}
