#pragma once

#include "xdyn/wave_models/WaveSpectralDensity.hpp"

/**
 *  \ingroup wave_models
 *  \section ex1 Example
 *  \snippet wave_models/unit_tests/JonswapSpectrumTest.cpp
 * JonswapSpectrum : public WaveSpectrumTest example
 *  \section ex2 Expected output
 *  \snippet wave_models/unit_tests/JonswapSpectrumTest.cpp
 * JonswapSpectrum : public WaveSpectrumTest expected output
 *  \see "Environmental Conditions and Environmental Loads", April 2014, DNV-RP-C205, Det Norske
 * Veritas AS, page 49
 *  \see "Hydrodynamique des Structures Offshore", 2002, Bernard Molin, Editions TECHNIP, page 43
 */
class JonswapSpectrum : public WaveSpectralDensity {
public:
    /**
     *  \brief JonswapSpectrum's only constructor
     *  \details Default constructor was disabled by making it private & providing no implementation
     */
    JonswapSpectrum(
        const double Hs,    //!< Significant wave height (in meters)
        const double Tp,    //!< Mean wave period (in seconds)
        const double gamma  //!< Non-dimensional peak shape parameter
    );

    /**
     *  \brief Computes the amplitude of the power spectrum at a given angular frequency
     *  \returns Amplitude of the power spectrum (in m^2 s)
     *  \snippet wave_models/unit_tests/JonswapSpectrumTest.cpp JonswaSpectrumTest example
     */
    double operator()(const double omega  //!< Angular frequency (\f$2\pi f\f$) in rad/s of the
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
