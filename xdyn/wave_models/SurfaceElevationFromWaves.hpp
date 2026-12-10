#pragma once

#include <memory>

#include "ssc/kinematics.hpp"

#include "xdyn/core/Observer.hpp"
#include "xdyn/wave_models/SurfaceElevationInterface.hpp"
#include "xdyn/wave_models/WaveModel.hpp"

/** Multiple (directional spreading+spectrum) pairs
 *  This is just a very thin layer around the WaveModel class.
 */
class SurfaceElevationFromWaves : public SurfaceElevationInterface {
public:
    explicit SurfaceElevationFromWaves(
        const std::vector<WaveModelPtr>& models,
        const std::pair<std::size_t, std::size_t> output_mesh_size =
            std::make_pair((std::size_t)0, (std::size_t)0),
        const ssc::kinematics::PointMatrixPtr& output_mesh =
            std::make_shared<ssc::kinematics::PointMatrix>("NED", 0));
    explicit SurfaceElevationFromWaves(
        const WaveModelPtr& model,
        const std::pair<std::size_t, std::size_t> output_mesh_size =
            std::make_pair((std::size_t)0, (std::size_t)0),
        const ssc::kinematics::PointMatrixPtr& output_mesh =
            std::make_shared<ssc::kinematics::PointMatrix>("NED", 0));

    std::vector<WaveModelPtr> get_models() const
    {
        return directional_spectra;
    }

    void serialize_wave_spectra_before_simulation(ObserverPtr& observer) const override;

private:
    SurfaceElevationFromWaves();  // Disabled

    std::vector<FlatDiscreteDirectionalWaveSpectrum>
    get_flat_directional_spectra(const double x, const double y, const double t) const override;

    /**
     * relative_wave_height expected output
     *  */
    std::vector<double> wave_height(
        const std::vector<double>& x,  //!< x-coordinates of the points, relative to the centre of
                                       //!< the NED frame, projected in the NED frame
        const std::vector<double>& y,  //!< y-coordinates of the points, relative to the centre of
                                       //!< the NED frame, projected in the NED frame
        const double t                 //!< Current instant (in seconds)
    ) const override;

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
     * 76
     *  See "Sea Loads on Ships and Offshore Structures", 1990, O.M. Faltinsen, Cambridge Ocean
     * Technology Series, page 16
     *  See "Hydrodynamique navale : théorie et modèles", 2009, Alain Bovis, Les Presses de
     * l'ENSTA, equation VI.34, page 183
     *  See "Seakeeping: ship behaviour in rough weather", 1989, A. R. J. M. Lloyd, Ellis Horwood
     * Series in Marine Technology, page 68
     * dynamic_pressure expected output
     *  */
    std::vector<double> dynamic_pressure(
        const double rho,                //!< water density (in kg/m^3)
        const double g,                  //!< gravity (in m/s^2)
        const std::vector<double>& x,    //!< x-positions in the NED frame (in meters)
        const std::vector<double>& y,    //!< y-positions in the NED frame (in meters)
        const std::vector<double>& z,    //!< z-positions in the NED frame (in meters)
        const std::vector<double>& eta,  //!< Wave elevations at (x,y) in the NED frame (in meters)
        const double t                   //!< Current time instant (in seconds)
    ) const override;

    std::vector<WaveModelPtr> directional_spectra;
};
