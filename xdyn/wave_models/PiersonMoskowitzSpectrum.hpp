#pragma once

#include "xdyn/wave_models/JonswapSpectrum.hpp"

/**
 *
 *
 * PiersonMoskowitzSpectrum : public WaveSpectrumTest example
 * PiersonMoskowitzSpectrum : public WaveSpectrumTest expected output
 *  See "Environmental Conditions and Environmental Loads", April 2014, DNV-RP-C205, Det Norske
 * Veritas AS, page 49
 *  See "Hydrodynamique des Structures Offshore", 2002, Bernard Molin, Editions TECHNIP, page 43
 */
class PiersonMoskowitzSpectrum : public JonswapSpectrum {
public:
    /**
     *  PiersonMoskowitzSpectrum only constructor
     *  Default constructor was disabled by making it private & providing no implementation
     */
    PiersonMoskowitzSpectrum(
        const double Hs,  //!< Significant wave height (in meters)
        const double Tp   //!< Mean wave period (in seconds));
    );

    WaveSpectralDensity* clone() const override;

private:
    PiersonMoskowitzSpectrum();  // Disabled
};
