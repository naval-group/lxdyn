#pragma once

#include <tuple>

/**
 *  This is the functor used to solve the dispersion relation to compute
 *         the wave number
 *  Provides the values of the function & its first & second derivatives.
 *           The function is $k\mapsto g\cdot k\cdot \tanh{kh} - \omega^2$\f
 */
class WaveNumberFunctor {
public:
    WaveNumberFunctor(
        const double h,     //!< Water depth (in meters)
        const double omega  //!< Angular frequency (in rad/s)
    );

    std::tuple<double, double, double> operator()(const double& k) const;

private:
    double h;
    double h2;
    double omega2;
    double g{9.81};
};
