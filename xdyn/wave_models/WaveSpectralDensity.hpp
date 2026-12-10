#pragma once

#include <cstdlib>
#include <vector>

class SumOfWaveSpectralDensities;

/** Interface for wave spectral densities (distribution of the wave height by frequency).
 *  Used with WaveDirectionalSpreading to construct a DirectionalWaveSpectrum
 */
class WaveSpectralDensity {
public:
    virtual ~WaveSpectralDensity() = default;
    /**  Computes the amplitude of the power spectrum at a given angular frequency
     *  Returns: Amplitude of the power spectrum (in m^2 s)
     */
    virtual double operator()(const double omega  //!< Angular frequency ($2\pi f$) in rad/s of
                                                  //!< the significant wave height
    ) const = 0;

    virtual WaveSpectralDensity* clone() const = 0;

    SumOfWaveSpectralDensities operator+(const WaveSpectralDensity& w) const;

    /**  Returns n angular frequencies between omega_min (included)
     *         and omega_max (also included)
     */
    virtual std::vector<double> get_angular_frequencies(
        const double omega_min,        //!< Minimum angular frequency (in rad/s)
        const double omega_max,        //!< Minimum angular frequency (in rad/s)
        const size_t n,                //!< Number of angular frequencies to return
        const bool equal_energy_bins,  //!< Choose omegas so the integral of S between two
                                       //!< successive omegas is constant
        const bool periodic =
            false,  //!< Pick frequencies whose wavelength divides the repetition size
        const std::vector<double>& sizes = {}  //!< Repetition sizes in metres, largest first
    ) const;

    /**  Compute wave number, in infinite depth.
     *  Returns: $\frac{omega^2}{g}$
     *  *  See "Environmental Conditions and Environmental Loads", April 2014, DNV-RP-C205, Det
     * Norske Veritas AS, page 51
     *  See "Hydrodynamique des Structures Offshore", 2002, Bernard Molin, Editions TECHNIP,
     * equation 3.22, page 67
     *  See "Hydrodynamique navale : théorie et modèles", 2009, Alain Bovis, Les Presses de
     * l'ENSTA, equation IV.20, page 107
     *  See "Environmental Conditions and Environmental Loads", April 2014, DNV-RP-C205, Det Norske
     * Veritas AS, page 47
     */
    double get_wave_number(
        const double omega  //!< Angular frequency (in radians)
    ) const;

    /**  Compute wave number, in finite depth.
     *  Returns: Solution of $omega^2=g\cdot k\cdot \tanh{kh}$\f
     *  See "Environmental Conditions and Environmental Loads", April 2014, DNV-RP-C205, Det Norske
     * Veritas AS, page 51
     *  See "Hydrodynamique des Structures Offshore", 2002, Bernard Molin, Editions TECHNIP,
     * equation 3.20, page 67
     *  See "Hydrodynamique navale : théorie et modèles", 2009, Alain Bovis, Les Presses de
     * l'ENSTA, equation IV.18, page 107
     *  See "Environmental Conditions and Environmental Loads", April 2014, DNV-RP-C205, Det Norske
     * Veritas AS, page 47
     */
    double get_wave_number(
        const double omega,  //!< Angular frequency (in radians)
        const double h       //!< Depth (in meters)
    ) const;
};
