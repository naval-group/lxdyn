#pragma once

#include "xdyn/wave_models/WaveSpectralDensity.hpp"

/**
 * JonswapSpectrum : public WaveSpectrumTest example
 * JonswapSpectrum : public WaveSpectrumTest expected output
 *  See "Environmental Conditions and Environmental Loads", April 2014, DNV-RP-C205, Det Norske
 * Veritas AS, page 49
 *  See "Hydrodynamique des Structures Offshore", 2002, Bernard Molin, Editions TECHNIP, page 43
 */
class JonswapSpectrum : public WaveSpectralDensity {
public:
    /**
     *  JonswapSpectrum's only constructor
     *  Default constructor was disabled by making it private & providing no implementation
     */
    JonswapSpectrum(
        const double Hs,    //!< Significant wave height (in meters)
        const double Tp,    //!< Mean wave period (in seconds)
        const double gamma  //!< Non-dimensional peak shape parameter
    );

    /**
     *  Computes the amplitude of the power spectrum at a given angular frequency
     *  Returns: Amplitude of the power spectrum (in m^2 s)
     */
    double operator()(const double omega  //!< Angular frequency ($2\pi f$) in rad/s of the
                                          //!< significant wave height
    ) const override;

    WaveSpectralDensity* clone() const override;

private:
    JonswapSpectrum();  // Disabled

    double Hs2;
    double Tp;
    double gamma;
    double omega0;
    double sigma_a;
    double sigma_b;
    double coeff;
};
