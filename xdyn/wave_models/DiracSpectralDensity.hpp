#pragma once

#include "xdyn/wave_models/WaveSpectralDensity.hpp"

/**
 *  Only one harmonic (cosine wave)
 */
class DiracSpectralDensity : public WaveSpectralDensity {
public:
    DiracSpectralDensity(
        const double
            omega0,      //!< Angular frequency ($2\pi f$) in rad/s of the significant wave height
        const double Hs  //!< Significant wave height (in meters)
    );

    /**
     *  Computes the amplitude of the power spectrum at a given angular frequency
     *  Returns: Amplitude of the power spectrum (in m^2 s)
     */
    double operator()(const double omega  //!< Angular frequency ($2\pi f$) in rad/s of the
                                          //!< significant wave height
    ) const override;

    /**
     *  A vector containing only omega0 (in rad/s)
     */
    std::vector<double> get_angular_frequencies(
        const double omega_min,
        const double omega_max,
        const size_t n,
        const bool constant_energy_bins,
        const bool periodic = false,
        const std::vector<double>& sizes = {}) const override;

    WaveSpectralDensity* clone() const override;

private:
    double omega0;
    double Hs;
};
