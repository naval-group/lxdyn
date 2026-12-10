#pragma once

#include "ssc/kinematics.hpp"

#include "xdyn/wave_models/SurfaceElevationInterface.hpp"

/** Flat sea surface.
 *  The relative height is zwave-z, so a negative
 *           value implies the point is above the water and a
 *           positive value implies it's underneath. This convention
 *           was chosen because it should simplify the computation of the
 *           hydrostatic forces (no sign change).
 */
class DefaultSurfaceElevation : public SurfaceElevationInterface {
public:
    DefaultSurfaceElevation(
        const double wave_height,
        const ssc::kinematics::PointMatrixPtr& output_mesh,
        const std::pair<std::size_t, std::size_t> output_mesh_size =
            std::make_pair((std::size_t)0, (std::size_t)0));

private:
    DefaultSurfaceElevation();  // Disabled

    /**  Flat sea surface model.
     *  Returns: zwave;
     */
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

    std::vector<double> dynamic_pressure(
        const double rho,                //!< water density (in kg/m^3)
        const double g,                  //!< gravity (in m/s^2)
        const std::vector<double>& x,    //!< x-positions in the NED frame (in meters)
        const std::vector<double>& y,    //!< y-positions in the NED frame (in meters)
        const std::vector<double>& z,    //!< z-positions in the NED frame (in meters)
        const std::vector<double>& eta,  //!< Wave elevations at (x,y) in the NED frame (in meters)
        const double t                   //!< Current time instant (in seconds)
    ) const override;

    std::vector<FlatDiscreteDirectionalWaveSpectrum>
    get_flat_directional_spectra(const double x, const double y, const double t) const override;

    double zwave;
};
