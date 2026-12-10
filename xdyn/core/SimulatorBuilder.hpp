#pragma once

#include <map>

#include "ssc/data_source.hpp"
#include "ssc/kinematics.hpp"

#include "xdyn/core/EnvironmentAndFrames.hpp"
#include "xdyn/core/Sim.hpp"
#include "xdyn/input/YamlSimulatorInput.hpp"
#include "xdyn/mesh/GeometricTypes3d.hpp"

class BodyBuilder;
using MeshMap = std::map<std::string, VectorOfVectorOfPoints>;

/*  Builds a Sim object which can be used with quicksolve
 *  This class is used to configure the Sim object for simulation.
 *           Models are built by the make_force_model and add_environment_model it is given.
 */
class SimulatorBuilder {
public:
    explicit SimulatorBuilder(
        const YamlSimulatorInput& input,
        ForcePtr (*make_force_model)(
            const YamlModel& yaml,
            const std::string& body_name,
            const EnvironmentAndFrames& env),
        void (*add_environment_model)(const YamlModel& yaml, EnvironmentAndFrames& env),
        const double t0 = 0.0,
        const ssc::data_source::DataSource& command_listener = ssc::data_source::DataSource());

    /**  Builds a Sim object using the supplied mesh map (one mesh per body)
     *  This function is mainly used in the integration tests.
     */
    Sim build(
        const MeshMap& input_meshes  //!< Map containing a mesh for each body
    ) const;

    /**  Builds a Sim object reading the meshes from files
     *  Reads the STL data from an STL file & call the version of
     *           the build method that accepts a MeshMap as input.
     */
    Sim build() const;

    std::vector<BodyPtr> get_bodies(
        const MeshMap& meshes,
        const std::vector<bool>& bodies_contain_surface_forces,
        std::map<std::string, double> Tmax) const;
    EnvironmentAndFrames build_environment_and_frames() const;
    std::vector<ListOfForces> get_forces(const EnvironmentAndFrames& env) const;
    StateType get_initial_states() const;
    YamlSimulatorInput get_parsed_yaml() const;
    MeshMap make_mesh_map() const;

    /**  Create a Kinematics object with transforms from NED to each body
     *  Returns: KinematicsPtr containing the initial transforms
     */
    void add_initial_transforms(
        const std::vector<BodyPtr>& bodies,  //!< Bodies containing the initial coordinates
        ssc::kinematics::KinematicsPtr& k) const;

    std::vector<bool> are_there_surface_forces_acting_on_body(
        const std::vector<ListOfForces>& forces) const;

private:
    SimulatorBuilder();  // Disabled
    std::map<std::string, double> get_max_history_length(
        const std::vector<ListOfForces>& forces_for_all_bodies) const;
    ListOfForces forces_from(const YamlBody& body, const EnvironmentAndFrames& env) const;
    VectorOfVectorOfPoints get_mesh(const YamlBody& body) const;

    YamlSimulatorInput input;
    std::shared_ptr<BodyBuilder> builder;
    ForcePtr (*make_force_model)(
        const YamlModel& yaml,
        const std::string& body_name,
        const EnvironmentAndFrames& env);
    void (*add_environment_model)(const YamlModel& yaml, EnvironmentAndFrames& env);
    ssc::data_source::DataSource command_listener;
    double t0;  //!< First time step (to initialize state history)
};
