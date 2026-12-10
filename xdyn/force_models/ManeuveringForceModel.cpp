/*
 * ManeuveringForceModel.cpp
 *
 *  Created on: Jan 19, 2015
 *      Author: cady
 */

#include "xdyn/force_models/ManeuveringForceModel.hpp"

#include "xdyn/core/EnvironmentAndFrames.hpp"
#include "xdyn/core/yaml2eigen.hpp"
#include "xdyn/exceptions/InvalidInputException.hpp"
#include "xdyn/force_models/maneuvering_DataSource_builder.hpp"
#include "xdyn/force_models/maneuvering_compiler.hpp"
#include "xdyn/yaml_parser/input_parsers.hpp"
#include "xdyn/yaml_parser/yaml_compat.h"

std::string ManeuveringForceModel::model_name()
{
    return "maneuvering";
}

ManeuveringForceModel::Input ManeuveringForceModel::parse(const std::string& yaml)
{
    ManeuveringForceModel::Input ret;
    YAML::Node node = YAML::Load(yaml);
    try {
        node["reference frame"] >> ret.frame_of_reference;
    } catch (YAML::Exception& e) {
        THROW(
            __PRETTY_FUNCTION__,
            InvalidInputException,
            "Unable to parse 'reference frame': it should contain the sub-nodes 'frame', 'x', 'y', 'z', 'phi', 'theta' and 'psi'.");
    }
    node["name"] >> ret.name;
    for (auto it = node.begin(); it != node.end(); ++it) {
        std::string key = "";
        it->first >> key;
        if (key == "commands") {
            node[key] >> ret.commands;
        } else if (key != "reference frame") {
            try {
                std::string value;
                node[key] >> value;
                ret.var2expr[key] = value;
            } catch (const YAML::Exception&) {
                THROW(
                    __PRETTY_FUNCTION__,
                    InvalidInputException,
                    "Unable to parse key '"
                        << key
                        << "': in maneuvering model, all keys should be symbolic expressions (parsed as strings) appart from 'reference frame' and 'commands'.");
            }
        }
    }
    return ret;
}

ManeuveringForceModel::ManeuveringForceModel(
    const Input& data,
    const std::string& body_name_,
    const EnvironmentAndFrames& env)
    : ForceModel(data.name, data.commands, data.frame_of_reference, body_name_, env)
    , ds(new ssc::data_source::DataSource())
{
    env.k->add(make_transform(data.frame_of_reference, data.name, env.rot));
    for (const auto& var2expr : data.var2expr) {
        m[var2expr.first] = maneuvering::compile(var2expr.second, env.rot);
    }
    ds->set("g", env.g);
    ds->set("nu", env.nu);
    ds->set("rho", env.rho);
    maneuvering::build_ds(*ds, m);
}

Wrench ManeuveringForceModel::get_force(
    const BodyStates& states,
    const double t,
    const EnvironmentAndFrames& env,
    const std::map<std::string, double>& commands) const
{
    ds->check_in(__PRETTY_FUNCTION__);
    ds->set("g", env.g);
    ds->set("nu", env.nu);
    ds->set("rho", env.rho);
    ds->set("states", states);
    ds->set("t", t);
    for (const auto& command : commands)
        ds->set(command.first, command.second);

    ssc::kinematics::Vector6d tau = ssc::kinematics::Vector6d::Zero();
    tau(0) = ds->get<double>("X");
    tau(1) = ds->get<double>("Y");
    tau(2) = ds->get<double>("Z");
    tau(3) = ds->get<double>("K");
    tau(4) = ds->get<double>("M");
    tau(5) = ds->get<double>("N");
    ds->check_out();
    return Wrench(ssc::kinematics::Point(name, 0, 0, 0), name, tau);
}

double ManeuveringForceModel::get_Tmax() const
{
    double Tmax = 0;
    for (const auto& it : m) {
        Tmax = std::max(Tmax, maneuvering::get_Tmax(it.second));
    }
    return Tmax;
}
