#pragma once

#include "xdyn/wave_models/WaveSpectralDensity.hpp"

/**
 *  \brief Only one harmonic (cosine wave)
 *  \details
 *  \ingroup wave_models
 *  \section ex1 Example
 *  \snippet wave_models/unit_tests/DiracSpectralDensityTest.cpp DiracSpectralDensityTest
 * example
 *  \section ex2 Expected output
 *  \snippet wave_models/unit_tests/DiracSpectralDensityTest.cpp DiracSpectralDensityTest
 * expected output
 */
class DiracSpectralDensity : public WaveSpectralDensity {
public:
    DiracSpectralDensity(
        const double
            omega0,  //!< Angular frequency (\f$2\pi f\f$) in rad/s of the significant wave height
        const double Hs  //!< Significant wave height (in meters)
    );

    /**
     *  \brief Computes the amplitude of the power spectrum at a given angular frequency
     *  \returns Amplitude of the power spectrum (in m^2 s)
     *  \snippet wave_models/unit_tests/DiracSpectralDensityTest.cpp DiracSpectralDensityTest
     * get_example
     */
    double operator()(const double omega  //!< Angular frequency (\f$2\pi f\f$) in rad/s of the
                                          //!< significant wave height
    ) const override;

    /**
     *  \brief A vector containing only omega0 (in rad/s)
     *  \snippet wave_models/unit_tests/DiracSpectralDensityTest.cpp DiracSpectralDensityTest
     * get_omega0_example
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
