#pragma once

#include "xdyn/wave_models/WaveDirectionalSpreading.hpp"

/**
 * Cos2sDirectionalSpreadingTest expected output
 *  See "Hydrodynamique navale : théorie et modèles", 2009, Alain Bovis, Les Presses de l'ENSTA,
 * page 131
 */
class Cos2sDirectionalSpreading : public WaveDirectionalSpreading {
public:
    Cos2sDirectionalSpreading(const double psi0, const double s);

    /**  Wave density by direction.
     *  Returns: Density (between 0 and 1, no unit)
     */
    double operator()(const double psi  //!< Primary wave direction in radians.
    ) const override;

    WaveDirectionalSpreading* clone() const override;

private:
    double s;
    double Fs{0};
};
