#pragma once

#include <memory>

#include "ssc/kinematics.hpp"

#include "xdyn/core/Observer.hpp"
#include "xdyn/mesh/GeometricTypes3d.hpp"
#include "xdyn/wave_models/SurfaceElevationGrid.hpp"

/**
 *  Interface to wave models
 *  It is this base class' responsibility to change the reference frame of the input point.
 */
class SurfaceElevationInterface {
public:
    explicit SurfaceElevationInterface(
        const ssc::kinematics::PointMatrixPtr& output_mesh,
        const std::pair<std::size_t, std::size_t>& output_mesh_size =
            std::make_pair((std::size_t)0, (std::size_t)0));

    virtual ~SurfaceElevationInterface() = default;

    /**  Computes surface elevation for each point on mesh.
     *  Updates the absolute surface elevation & the relative wave height.
     */
    void update_surface_elevation(
        const ssc::kinematics::PointMatrixPtr&
            M,  //!< Points for which to compute the relative wave height
        const ssc::kinematics::KinematicsPtr&
            k,          //!< Object used to compute the transforms to the NED frame
        const double t  //!< Current instant (in seconds)
    );

    /**  Returns the relative wave height computed by update_surface_elevation
     *  Returns: zwave - z for each point in mesh.
     */
    std::vector<double> get_relative_wave_height() const;

    /**  Returns the absolute wave height (z coordinate in NED frame) computed by
     * update_surface_elevation
     *  Returns: zwave for each point (x,y) in mesh.
     */
    std::vector<double> get_surface_elevation() const;

    /**  Returns the pair of number of points describing the surface elevation mesh
     *  Returns: pair (nx,ny)
     */
    std::pair<std::size_t, std::size_t> get_output_mesh_size() const
    {
        return output_mesh_size;
    }

    /**  Computes the orbital velocity at given points.
     *  Returns: Velocity of the fluid at given points & instant, in m/s
     */
    ssc::kinematics::PointMatrix get_and_check_orbital_velocity(
        const double g,                 //!< gravity (in m/s^2)
        const std::vector<double>& x,   //!< x-positions in the NED frame (in meters)
        const std::vector<double>& y,   //!< y-positions in the NED frame (in meters)
        const std::vector<double>& z,   //!< z-positions in the NED frame (in meters)
        const double t,                 //!< Current time instant (in seconds)
        const std::vector<double>& eta  //!< Wave elevations at (x,y) in the NED frame (in meters)
    ) const;

    /**  Computes the dynamic pressure at given points.
     *  The input point matrix P can be projected into any reference
     *           frame: this method will request a transform from a
     *           Kinematics object to express it in the NED frame.
     *  Returns: Pdyn (in Pascal)
     */
    std::vector<double> get_dynamic_pressure(
        const double rho,                       //!< Water density (in kg/m^3)
        const double g,                         //!< Gravity (in m/s^2)
        const ssc::kinematics::PointMatrix& P,  //!< Positions of points P, relative to the centre
                                                //!< of the NED frame, but projected in any frame
        const ssc::kinematics::KinematicsPtr&
            k,                           //!< Object used to compute the transforms to the NED frame
        const std::vector<double>& eta,  //!< Wave elevation at P in the NED frame (in meters)
        const double t                   //!< Current instant (in seconds)
    ) const;

    std::vector<double> get_and_check_dynamic_pressure(
        const double rho,                //!< water density (in kg/m^3)
        const double g,                  //!< gravity (in m/s^2)
        const std::vector<double>& x,    //!< x-positions in the NED frame (in meters)
        const std::vector<double>& y,    //!< y-positions in the NED frame (in meters)
        const std::vector<double>& z,    //!< z-positions in the NED frame (in meters)
        const std::vector<double>& eta,  //!< Wave elevations at (x,y) in the NED frame (in meters)
        const double t                   //!< Current time instant (in seconds)
    ) const;

    /**  Computes the wave heights at the points given in the 'output' section of the YAML
     * file.
     *  Returns: Vector of coordinates on the free surface (in the NED frame),
     *           the z coordinate being the wave height (in meters), for each
     *           point in output_mesh
     */
    ssc::kinematics::PointMatrix get_waves_on_mesh(
        const ssc::kinematics::KinematicsPtr&
            k,          //!< Object used to compute the transforms to the NED frame
        const double t  //!< Current instant (in seconds)
    ) const;

    /**  Computes the wave heights at the points given in the 'output' section of the YAML
     * file.
     *  Returns: a structure containing vector x, vector y and
     *           matrix z where
     *           - x gives the X-variation of the mesh
     *           - y gives the Y-variation of the mesh
     *           - z gives the associated free surface elevation in
     *           the NED frame.
     */
    SurfaceElevationGrid get_waves_on_mesh_as_a_grid(
        const ssc::kinematics::KinematicsPtr&
            k,          //!< Object used to compute the transforms to the NED frame
        const double t  //!< Current instant (in seconds)
    ) const;

    /**  Computes the wave heights on a mesh. Used by get_waves_on_mesh
     *  Returns: Vector of coordinates on the free surface (in the NED frame),
     *           the z coordinate being the wave height (in meters), for each
     *           point in P
     */
    ssc::kinematics::PointMatrix get_points_on_free_surface(
        const double t,                              //!< Current instant (in seconds)
        const ssc::kinematics::PointMatrixPtr& Mned  //!< Output mesh in NED frame
    ) const;

    /**  Computes the surface elevation at given points.
     *  Returns: Surface elevations of a list of points at a given instant, in meters.
     *  Returns: zwave - z
     */
    std::vector<double> get_and_check_wave_height(
        const std::vector<double>& x,  //!< x-coordinates of the points, relative to the centre of
                                       //!< the NED frame, projected in the NED frame
        const std::vector<double>& y,  //!< y-coordinates of the points, relative to the centre of
                                       //!< the NED frame, projected in the NED frame
        const double t                 //!< Current instant (in seconds)
    ) const;

    virtual void serialize_wave_spectra_before_simulation(ObserverPtr& observer) const;

    virtual std::vector<FlatDiscreteDirectionalWaveSpectrum>
    get_flat_directional_spectra(const double x, const double y, const double t) const = 0;
    /**  If the wave output mesh is not defined in NED, use Kinematics to update its x-y
     * coordinates
     */

private:
    /**  Surface elevation
     *  Returns: Surface elevations of a list of points at a given instant, in meters.
     *  See "Environmental Conditions and Environmental Loads", April 2014, DNV-RP-C205, Det Norske
     * Veritas AS, page 47
     *  See "Hydrodynamique des Structures Offshore", 2002, Bernard Molin, Editions TECHNIP, page
     * 76
     *  See "Sea Loads on Ships and Offshore Structures", 1990, O.M. Faltinsen, Cambridge Ocean
     * Technology Series, page 29
     *  See "Hydrodynamique navale : théorie et modèles", 2009, Alain Bovis, Les Presses de
     * l'ENSTA, equation IV.20, page 125
     *  Returns: zwave - z
     */
    virtual std::vector<double> wave_height(
        const std::vector<double>& x,  //!< x-coordinates of the points, relative to the centre of
                                       //!< the NED frame, projected in the NED frame
        const std::vector<double>& y,  //!< y-coordinates of the points, relative to the centre of
                                       //!< the NED frame, projected in the NED frame
        const double t                 //!< Current instant (in seconds)
    ) const = 0;

    /**
     *  Orbital velocity
     *  Returns: Velocity of the fluid at given points & instant, in m/s
     */
    virtual ssc::kinematics::PointMatrix orbital_velocity(
        const double g,                 //!< gravity (in m/s^2)
        const std::vector<double>& x,   //!< x-positions in the NED frame (in meters)
        const std::vector<double>& y,   //!< y-positions in the NED frame (in meters)
        const std::vector<double>& z,   //!< z-positions in the NED frame (in meters)
        const double t,                 //!< Current time instant (in seconds)
        const std::vector<double>& eta  //!< Wave elevations at (x,y) in the NED frame (in meters)
    ) const = 0;

    /**  Unsteady pressure field induced by undisturbed waves. Used to compute the
     * Froude-Krylov forces.
     *  Also called "subsurface pressure" (DNV), "unsteady pressure" (Faltinsen) or
     * constant pressure contour (Lloyd) The dynamic pressure is in fact one of the terms of
     * Bernoulli's equation, which can be derived from the conservation of energy for a fluid in
     * motion.
     *           $$\int_C \frac{\partial \Phi_I(x,y,z,t)}{\partial t}$$
     *  Returns: Dynamic pressure in Pascal
     *  See "Environmental Conditions and Environmental Loads", April 2014, DNV-RP-C205, Det Norske
     * Veritas AS, page 47
     *  See "Hydrodynamique des Structures Offshore", 2002, Bernard Molin, Editions TECHNIP, page
     * 76
     *  See "Sea Loads on Ships and Offshore Structures", 1990, O.M. Faltinsen, Cambridge Ocean
     * Technology Series, page 16
     *  See "Hydrodynamique navale : théorie et modèles", 2009, Alain Bovis, Les Presses de
     * l'ENSTA, equation VI.34, page 183
     *  See "Seakeeping: ship behaviour in rough weather", 1989, A. R. J. M. Lloyd, Ellis Horwood
     * Series in Marine Technology, page 68
     */
    virtual std::vector<double> dynamic_pressure(
        const double rho,                //!< water density (in kg/m^3)
        const double g,                  //!< gravity (in m/s^2)
        const std::vector<double>& x,    //!< x-positions in the NED frame (in meters)
        const std::vector<double>& y,    //!< y-positions in the NED frame (in meters)
        const std::vector<double>& z,    //!< z-positions in the NED frame (in meters)
        const std::vector<double>& eta,  //!< Wave elevations at (x,y) in the NED frame (in meters)
        const double t                   //!< Current time instant (in seconds)
    ) const = 0;
    ssc::kinematics::PointMatrixPtr get_output_mesh_in_NED_frame(
        const ssc::kinematics::KinematicsPtr&
            k  //!< Object used to compute the transforms to the NED frame
    ) const;

    /// Mesh defined in the 'output' section of the YAML file. Points at which we want to know the
    /// wave height at each instant
    ssc::kinematics::PointMatrixPtr output_mesh;
    /// Mesh size defined as a pair containing nx and ny
    std::pair<std::size_t, std::size_t> output_mesh_size;
    std::vector<double> relative_wave_height_for_each_point_in_mesh;
    std::vector<double> surface_elevation_for_each_point_in_mesh;
};

using SurfaceElevationPtr = std::shared_ptr<SurfaceElevationInterface>;
