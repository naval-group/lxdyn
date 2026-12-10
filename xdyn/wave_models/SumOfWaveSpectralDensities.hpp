#pragma once

#include <memory>

#include "ssc/macros.hpp"

#include "xdyn/wave_models/WaveSpectralDensity.hpp"

using WaveSpectralDensityPtr = std::shared_ptr<WaveSpectralDensity>;

/** Class returned when summing two WaveSpectralDensity objects
 */
class SumOfWaveSpectralDensities : public WaveSpectralDensity {
public:
    SumOfWaveSpectralDensities() = default;
    explicit SumOfWaveSpectralDensities(const WaveSpectralDensity& w);
    SumOfWaveSpectralDensities(const WaveSpectralDensity& w1, const WaveSpectralDensity& w2);
    explicit SumOfWaveSpectralDensities(const std::vector<WaveSpectralDensity>& ws);
    double operator()(const double omega  //!< Angular frequency ($2\pi f$) in rad/s of the
                                          //!< significant wave height
    ) const override;

    WaveSpectralDensity* clone() const override;

    /**  Returns n angular frequencies between omega_min (included)
     *         and omega_max (also included)
     */
    std::vector<double> get_angular_frequencies(
        const double omega_min,        //!< Minimum angular frequency (in rad/s)
        const double omega_max,        //!< Maximum angular frequency (in rad/s)
        const size_t n,                //!< Number of angular frequencies to return
        const bool equal_energy_bins,  //!< Choose omegas so the integral of S between two
                                       //!< successive omegas is constant
        const bool periodic =
            false,  //!< Pick frequencies whose wavelength divides the repetition size
        const std::vector<double>& sizes = {}  //!< Repetition sizes in metres, largest first
    ) const override;

private:
    std::vector<WaveSpectralDensityPtr> terms;
};
