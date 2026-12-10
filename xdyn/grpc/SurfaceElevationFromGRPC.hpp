#pragma once

#include "xdyn/wave_models/SurfaceElevationInterface.hpp"

struct YamlGRPC;

/** Call an external "wave" model through a gRPC interface (cf. https://grpc.io/)
 */
class SurfaceElevationFromGRPC : public SurfaceElevationInterface {
public:
    SurfaceElevationFromGRPC(
        const YamlGRPC& yaml,
        const ssc::kinematics::PointMatrixPtr& output_mesh);
    ~SurfaceElevationFromGRPC() override;

    /**  Calculate radiation forces using first order force RAO
     *  Returns: Force (or torque), depending on the RAO
     */
    double evaluate_rao(
        const double x,  //!< x-position of the RAO's calculation point in the NED frame (in meters)
        const double y,  //!< y-position of the RAO's calculation point in the NED frame (in meters)
        const double t,  //!< Current time instant (in seconds)
        const std::vector<std::vector<double>>& rao_module,  //!< Module of the RAO
        const std::vector<std::vector<double>>& rao_phase    //!< Phase of the RAO
    ) const;

    /**  Surface elevation
     *  Returns: Elevation of a point at a given instant, in meters.
     *  See "Environmental Conditions and Environmental Loads", April 2014, DNV-RP-C205, Det Norske
     * Veritas AS, page 47
     *  See "Hydrodynamique des Structures Offshore", 2002, Bernard Molin, Editions TECHNIP, page
     * 76
     *  See "Sea Loads on Ships and Offshore Structures", 1990, O.M. Faltinsen, Cambridge Ocean
     * Technology Series, page 29
     *  See "Hydrodynamique navale : théorie et modèles", 2009, Alain Bovis, Les Presses de
     * l'ENSTA, equation IV.20, page 125
     */
    std::vector<double> wave_height(
        const std::vector<double>& x,  //!< x-position in the NED frame (in meters)
        const std::vector<double>& y,  //!< y-position in the NED frame (in meters)
        const double t                 //!< Current time instant (in seconds)
    ) const override;

    /**  Unsteady pressure field induced by undisturbed waves. Used to compute the
     * Froude-Krylov forces.
     *  Also called "subsurface pressure" (by DNV), "unsteady pressure" (by Faltinsen) or
     * constant pressure contour (by Lloyd) The dynamic pressure is in fact one of the terms of
     * Bernoulli's equation, which can be derived from the conservation of energy for a fluid in
     * motion.
     *           $$\int_C \frac{\partial \Phi_I(x,y,z,t)}{\partial t}$$
     *  Returns: Dynamic pressure in Pascal
     *  See "Environmental Conditions and Environmental Loads", April 2014, DNV-RP-C205, Det Norske
     * Veritas AS, page 47
     *  See "Hydrodynamique des Structures Offshore", 2002, Bernard Molin, Editions TECHNIP, page
     * 185
     *  See "Sea Loads on Ships and Offshore Structures", 1990, O.M. Faltinsen, Cambridge Ocean
     * Technology Series, page 16
     *  See "Hydrodynamique navale : théorie et modèles", 2009, Alain Bovis, Les Presses de
     * l'ENSTA, equation VI.34, page 183
     *  See "Seakeeping: ship behaviour in rough weather", 1989, A. R. J. M. Lloyd, Ellis Horwood
     * Series in Marine Technology, page 68
     *  See "The dynamic of marine craft", 2004, Lewandoski, page 148
     */
    std::vector<double> dynamic_pressure(
        const double rho,                //!< water density (in kg/m^3)
        const double g,                  //!< gravity (in m/s^2)
        const std::vector<double>& x,    //!< x-position in the NED frame (in meters)
        const std::vector<double>& y,    //!< y-position in the NED frame (in meters)
        const std::vector<double>& z,    //!< z-position in the NED frame (in meters)
        const std::vector<double>& eta,  //!< Wave elevation at (x,y) in the NED frame (in meters)
        const double t                   //!< Current time instant (in seconds)
    ) const override;

    /**  Wave velocity (projected in the NED frame, at a point (x,y,z)).
     *  Returns: Orbital velocity in m/s
     *  See "Environmental Conditions and Environmental Loads", April 2014, DNV-RP-C205, Det Norske
     * Veritas AS, page 47
     *  See "Hydrodynamique des Structures Offshore", 2002, Bernard Molin, Editions TECHNIP, page
     * 70
     *  See "Sea Loads on Ships and Offshore Structures", 1990, O.M. Faltinsen, Cambridge Ocean
     * Technology Series, page 16
     *  See "Seakeeping: ship behaviour in rough weather", 1989, A. R. J. M. Lloyd, Ellis Horwood
     * Series in Marine Technology, page 75
     *  See "The dynamic of marine craft", 2004, Lewandoski, page 148
     */
    /**
     *  Orbital velocity
     *  Returns: Velocity of the fluid at a given point & instant, in m/s
     */
    ssc::kinematics::Point orbital_velocity(
        const double g,   //!< gravity (in m/s^2)
        const double x,   //!< x-position in the NED frame (in meters)
        const double y,   //!< y-position in the NED frame (in meters)
        const double z,   //!< z-position in the NED frame (in meters)
        const double t,   //!< z-position in the NED frame (in meters)
        const double eta  //!< Wave elevation at (x,y) in the NED frame (in meters)
    ) const;
    /**
     *  Orbital velocity
     *  Returns: Velocity of the fluid at given points & instant, in m/s
     */
    ssc::kinematics::PointMatrix orbital_velocity(
        const double g,                 //!< gravity (in m/s^2)
        const std::vector<double>& x,   //!< x-positions in the NED frame (in meters)
        const std::vector<double>& y,   //!< y-positions in the NED frame (in meters)
        const std::vector<double>& z,   //!< z-positions in the NED frame (in meters)
        const double t,                 //!< Current time instant (in seconds)
        const std::vector<double>& eta  //!< Wave elevations at (x,y) in the NED frame (in meters)
    ) const override;

private:
    std::vector<FlatDiscreteDirectionalWaveSpectrum>
    get_flat_directional_spectra(const double x, const double y, const double t) const override;
    SurfaceElevationFromGRPC();  // Disabled (private & without implementation)
    class Impl;
    std::unique_ptr<Impl> pimpl;
};
