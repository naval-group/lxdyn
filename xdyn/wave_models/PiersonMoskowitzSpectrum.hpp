#pragma once

#include "xdyn/wave_models/JonswapSpectrum.hpp"

/**
 *  \brief
 *  \details
 *  \ingroup wave_models
 *  \section ex1 Example
 *  \snippet wave_models/unit_tests/PiersonMoskowitzSpectrumTest.cpp
 * PiersonMoskowitzSpectrum : public WaveSpectrumTest example
 *  \section ex2 Expected output
 *  \snippet wave_models/unit_tests/PiersonMoskowitzSpectrumTest.cpp
 * PiersonMoskowitzSpectrum : public WaveSpectrumTest expected output
 *  \see "Environmental Conditions and Environmental Loads", April 2014, DNV-RP-C205, Det Norske
 * Veritas AS, page 49
 *  \see "Hydrodynamique des Structures Offshore", 2002, Bernard Molin, Editions TECHNIP, page 43
 */
class PiersonMoskowitzSpectrum : public JonswapSpectrum {
public:
    /**
     *  \brief PiersonMoskowitzSpectrum only constructor
     *  \details Default constructor was disabled by making it private & providing no implementation
     */
    PiersonMoskowitzSpectrum(
        const double Hs,  //!< Significant wave height (in meters)
        const double Tp   //!< Mean wave period (in seconds));
    );

    WaveSpectralDensity* clone() const override;

private:
    PiersonMoskowitzSpectrum();  // Disabled
};
