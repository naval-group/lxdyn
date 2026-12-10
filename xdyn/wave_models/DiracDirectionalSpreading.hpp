#pragma once

#include "xdyn/wave_models/WaveDirectionalSpreading.hpp"

/** No directional spreading: 1 in a particular direction theta0 & zero elsewhere?
 * DiracDirectionalSpreadingTest expected output
 */
class DiracDirectionalSpreading : public WaveDirectionalSpreading {
public:
    explicit DiracDirectionalSpreading(
        const double psi0  //!< Primary wave direction (NED, "coming from") in radians
    );

    /**
     *  Wave density by direction.
     *  Equals one if psi=psi0 & 0 otherwise.
     *  Returns: Density (between 0 and 1, no unit)
     */
    double operator()(const double psi  //!< Primary wave direction in radians.
    ) const override;

    WaveDirectionalSpreading* clone() const override;

    /**
     *  Returns a vector containing only psi0
     */
    std::vector<double> get_directions(
        const size_t n,              //!< Ignored
        const bool periodic = false  //!< Ignored
    ) const override;

private:
    DiracDirectionalSpreading();  // Disabled
};
