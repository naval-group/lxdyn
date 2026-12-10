#pragma once

#include "xdyn/wave_models/WaveSpectralDensity.hpp"

/**
 *  \ingroup wave_models
 *  \section ex1 Example
 *  \snippet wave_models/unit_tests/BretschneiderSpectrumTest.cpp BretschneiderSpectrumTest
 * example
 *  \section ex2 Expected output
 *  \snippet wave_models/unit_tests/BretschneiderSpectrumTest.cpp BretschneiderSpectrumTest
 * expected output
 */
class BretschneiderSpectrum : public WaveSpectralDensity {
public:
    /**
     *  \brief BretschneiderSpectrum only constructor
     *  \details Default constructor was disabled by making it private & providing no implementation
     */
    BretschneiderSpectrum(
        const double Hs,  //!< Significant wave height (in meters)
        const double Tp   //!< Mean wave period (in seconds)
    );

    /**
     *  \brief Computes the amplitude of the power spectrum at a given angular frequency
     *  \returns Amplitude of the power spectrum (in m^2 s)
     *  \snippet wave_models/unit_tests/BretschneiderSpectrumTest.cpp
     * BretschneiderSpectrumTest example
     */
    double operator()(const double omega  //!< Angular frequency (\f$2\pi f\f$) in rad/s of the
                                          //!< significant wave height
    ) const override;

    WaveSpectralDensity* clone() const override;

private:
    BretschneiderSpectrum();  // Disabled
    double Hs2;
    double Tp;
    double omega0;
};
