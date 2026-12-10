#pragma once

#include "xdyn/wave_models/WaveSpectralDensity.hpp"

class BretschneiderSpectrum : public WaveSpectralDensity {
public:
    /**
     *  BretschneiderSpectrum only constructor
     *  Default constructor was disabled by making it private & providing no implementation
     */
    BretschneiderSpectrum(
        const double Hs,  //!< Significant wave height (in meters)
        const double Tp   //!< Mean wave period (in seconds)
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
    BretschneiderSpectrum();  // Disabled
    double Hs2;
    double Tp;
    double omega0;
};
