/*
 * GMForceModel.cpp
 *
 *  Created on: Apr 13, 2015
 *      Author: cady
 */

#include "xdyn/force_models/GMForceModel.hpp"

#include "xdyn/core/Body.hpp"
#include "xdyn/core/BodyWithSurfaceForces.hpp"
#include "xdyn/core/Observer.hpp"
#include "xdyn/exceptions/InvalidInputException.hpp"
#include "xdyn/force_models/ExactHydrostaticForceModel.hpp"
#include "xdyn/force_models/FastHydrostaticForceModel.hpp"
#include "xdyn/force_models/calculate_gz.hpp"
#include "xdyn/yaml_parser/parse_unit_value.hpp"
#include "xdyn/yaml_parser/yaml_compat.h"

namespace {
ForcePtr make_hydrostatic_force_model(
    const std::string& name,
    const std::string& body_name,
    const EnvironmentAndFrames& env)
{
    if (name == ExactHydrostaticForceModel::model_name()) {
        return std::make_shared<ExactHydrostaticForceModel>(body_name, env);
    }
    if (name == FastHydrostaticForceModel::model_name()) {
        return std::make_shared<FastHydrostaticForceModel>(body_name, env);
    }
    THROW(
        __PRETTY_FUNCTION__,
        InvalidInputException,
        "Couldn't find any suitable hydrostatic force model: "
            << "received '" << name << "', expected one of '"
            << ExactHydrostaticForceModel::model_name() << "' or '"
            << FastHydrostaticForceModel::model_name() << "'");
}
}  // namespace

std::string GMForceModel::model_name()
{
    return "GM";
}

GMForceModel::GMForceModel(
    const Input& data,
    const std::string& body_name_,
    const EnvironmentAndFrames& env)
    : ImmersedSurfaceForceModel(model_name(), body_name_, env)
    , dphi(data.roll_step)
    , env(env)
    , GM(0)
    , GZ(0)
{
    if (env.w.use_count() == 0) {
        THROW(
            __PRETTY_FUNCTION__,
            InvalidInputException,
            "Force model '" << model_name() << "' needs a wave model, even if it's 'no waves'");
    }
    underlying_hs_force_model =
        make_hydrostatic_force_model(data.name_of_hydrostatic_force_model, get_body_name(), env);
}

double GMForceModel::get_GM() const
{
    return GM;
}

GMForceModel::Input GMForceModel::parse(const std::string& yaml)
{
    YAML::Node node = YAML::Load(yaml);
    Input ret;
    node["name of hydrostatic force model"] >> ret.name_of_hydrostatic_force_model;
    xdyn::yaml_parser::parse_uv(node["roll step"], ret.roll_step);
    return ret;
}

BodyStates GMForceModel::get_shifted_states(const BodyStates& states, const double t) const
{
    auto euler = states.get_angles(states.convention);
    euler.phi -= dphi;
    const auto quaternions = states.convert(euler, states.convention);
    BodyStates new_states = states;
    new_states.qr.record(t + 1, std::get<0>(quaternions));
    new_states.qi.record(t + 1, std::get<1>(quaternions));
    new_states.qj.record(t + 1, std::get<2>(quaternions));
    new_states.qk.record(t + 1, std::get<3>(quaternions));
    return new_states;
}

double GMForceModel::get_gz_for_shifted_states(
    const BodyStates& states,
    const double t,
    const EnvironmentAndFrames& env) const
{
    BodyStates new_states = get_shifted_states(states, t);
    YamlFilteredStates y;
    BodyWithSurfaceForces body_for_gm(new_states, 0, BlockedDOF(YamlBlockedDOF()), y);
    body_for_gm.reset_history();
    body_for_gm.update(env, new_states.get_current_state_values(), t);
    const auto hs_force =
        underlying_hs_force_model->get_force(body_for_gm.get_states(), t, env, {});
    const auto hs_force_in_NED =
        hs_force.change_point_and_frame(ssc::kinematics::Point("NED", 0, 0, 0), "NED", env.k);
    return calculate_gz(
        env.k->get("NED", body_name),
        ssc::kinematics::Wrench(hs_force_in_NED.get_point(), hs_force_in_NED.to_vector()));
}

Wrench GMForceModel::get_force(
    const BodyStates& states,
    const double t,
    const EnvironmentAndFrames& env,
    const std::map<std::string, double>& /*commands*/) const
{
    const auto ret = underlying_hs_force_model->get_force(states, t, env, {});
    const auto hydrostatic_force_in_NED =
        ret.change_point_and_frame(ssc::kinematics::Point("NED", 0, 0, 0), "NED", env.k);
    const double gz1 = calculate_gz(
        env.k->get("NED", body_name),
        ssc::kinematics::Wrench(
            hydrostatic_force_in_NED.get_point(),
            hydrostatic_force_in_NED.to_vector()));
    const double gz2 = get_gz_for_shifted_states(states, t, env);
    GM = (gz1 - gz2) / dphi;
    GZ = (gz1 + gz2) / 2;
    // Make sure to call get_force again to restore the cache: otherwise calculating GZ & GM will
    // have modified latest_force_in_body_frame (and then Kinematics object)
    // but won't be detected by ForceModel::operator()
    BodyWithSurfaceForces body(states, 0, BlockedDOF(YamlBlockedDOF()), YamlFilteredStates());
    body.update_kinematics(states.get_current_state_values(), env.k);
    underlying_hs_force_model->get_force(states, t, env, {});
    return ret;
}

void GMForceModel::extra_observations(Observer& observer) const
{
    observer.write_before_solver_step(
        GM,
        DataAddressing(
            std::vector<std::string>{"efforts", get_body_name(), get_name(), "GM"},
            std::string("GM(") + get_body_name() + ")"));
    observer.write_before_solver_step(
        GZ,
        DataAddressing(
            std::vector<std::string>{"efforts", get_body_name(), get_name(), "GZ"},
            std::string("GZ(") + get_body_name() + ")"));
}

double GMForceModel::pe(const BodyStates&, const std::vector<double>&, const EnvironmentAndFrames&)
    const
{
    return 0;
}

std::function<GMForceModel::DF(
    const FacetIterator&,
    const size_t,
    const EnvironmentAndFrames&,
    const BodyStates&,
    const double)>
GMForceModel::get_dF(
    const FacetIterator& /*begin_facet*/,
    const FacetIterator& /*end_facet*/,
    const EnvironmentAndFrames& /*env*/,
    const BodyStates& /*states*/,
    const double /*t*/) const
{
    return [](const FacetIterator&,
              const size_t,
              const EnvironmentAndFrames&,
              const BodyStates&,
              const double /*t*/) { return GMForceModel::DF(EPoint(), EPoint()); };
}
