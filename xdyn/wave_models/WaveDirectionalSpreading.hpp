#pragma once

#include <cstdlib>
#include <vector>

class SumOfWaveDirectionalSpreadings;

/**
 *  Distribution of the wave height by direction.
 *  Used with WaveSpectralDensity to construct a DirectionalWaveSpectrum
 * WaveDirectionalSpreadingTest expected output
 *  See "Environmental Conditions and Environmental Loads", April 2014, DNV-RP-C205, Det Norske
 * Veritas AS, page 51
 *  See "Hydrodynamique des Structures Offshore", 2002, Bernard Molin, Editions TECHNIP, page 46
 *  See "Hydrodynamique navale : théorie et modèles", 2009, Alain Bovis, Les Presses de l'ENSTA,
 * page 131
 *  See "Seakeeping: ship behaviour in rough weather", 1989, A. R. J. M. Lloyd, Ellis Horwood
 * Series in Marine Technology, page 113
 */
class WaveDirectionalSpreading {
public:
    WaveDirectionalSpreading();
    explicit WaveDirectionalSpreading(
        const double psi0  //!< Primary wave direction (NED, "coming from") in radians
    );
    virtual ~WaveDirectionalSpreading() = default;

    /**
     * Wave density by direction.
     * Its integral should evaluate to one (because it is a probability density)
     *          The angle convention is "coming from" & the angles are expressed in the
     *          NED frame: 0° corresponds to waves coming from the South and propagating to the
     * North & 90° corresponds to waves coming from the West and propagating the East.
     * Returns: Density (between 0 and 1, no unit)
     */
    virtual double operator()(const double psi  //!< Primary wave direction in radians.
    ) const = 0;

    virtual WaveDirectionalSpreading* clone() const = 0;

    /**
     *  Returns n directions between 0 (included) and 2 pi (excluded)
     */
    virtual std::vector<double> get_directions(
        const size_t n,              //!< Number of angles to return
        const bool periodic = false  //!< Pick directions that make the wave field periodic in space
    ) const;

    /**  Coprime pairs (m,n), each repeated eight times
     *  A wave travelling along atan2(n,m) with m and n coprime closes on itself over a
     *  square domain, which is what makes the field repeat. Each pair yields the eight directions
     *  obtained by swapping and negating m and n, hence the repetition: get_directions consumes
     *  one distinct pair every eight entries.
     */
    std::vector<std::pair<int, int>> build_coprimes(const size_t n) const;

    SumOfWaveDirectionalSpreadings operator+(const WaveDirectionalSpreading& w) const;

protected:
    double psi0;  //!< Primary wave direction (NED, "coming from") in radians
};
