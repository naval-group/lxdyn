#pragma once

#include "xdyn/core/Body.hpp"
#include "xdyn/mesh/GeometricTypes3d.hpp"

struct YamlAngle;
struct YamlDynamics6x6Matrix;
struct YamlRotation;

/**
 *  Builds a Body object from the YAML & STL describing it
 */
class BodyBuilder {
public:
    /** It makes no sense to build a 'Body' object without knowing
     *           the rotation conventions, which is why this is the only
     *           constructor available.
     */
    explicit BodyBuilder(const YamlRotation& convention);

    /** Build a 'Body' object from YAML & STL data
     *  Returns: New Body object
     */
    BodyPtr build(
        const YamlBody& input,
        const VectorOfVectorOfPoints& mesh,
        const size_t idx,
        const double t0,
        const YamlRotation& convention,
        const double Tmax,
        const bool has_surface_forces = false) const;

    /** Only used for testing purposes when we don't want to go
     *           through the hassle of defining the inertia matrix & initial
     *           positions
     *  Returns: New Body object
     */
    BodyPtr build(
        const std::string& name,
        const VectorOfVectorOfPoints& mesh,
        const size_t idx,
        const double t0,
        const YamlRotation& convention,
        const double Tmax,
        const bool has_surface_forces = false) const;

private:
    BodyBuilder();  // Disabled

    void add_inertia(
        BodyStates& states,
        const YamlDynamics6x6Matrix& rigid_body_inertia,
        const YamlDynamics6x6Matrix& added_mass) const;

    /** Puts the mesh in the body frame
     *  Uses the body frame's initial position relative to the mesh
     */
    void change_mesh_ref_frame(BodyStates& states, const VectorOfVectorOfPoints& mesh) const;

    /// Rotation convention (describes how we can build a rotation matrix from three angles)
    YamlRotation rotations;
};

bool is_symmetric(const Eigen::MatrixXd& m);
bool is_symmetric_definite_positive(const Eigen::MatrixXd& m);
Eigen::Matrix<double, 6, 6> build_added_matrix(
    const std::string& states_name,
    const YamlDynamics6x6Matrix& added_mass);
