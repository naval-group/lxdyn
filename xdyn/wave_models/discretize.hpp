#pragma once

#include "xdyn/input/YamlRadiationDamping.hpp"
#include "xdyn/wave_models/DiscreteDirectionalWaveSpectrum.hpp"

class Stretching;
class WaveSpectralDensity;
class WaveDirectionalSpreading;

DiscreteDirectionalWaveSpectrum add_constant_phases(
    DiscreteDirectionalWaveSpectrum spectrum,
    const double constant_phase);

/** Phases uniform in [0, 2π), reproducible from the seed */
DiscreteDirectionalWaveSpectrum add_random_phases(
    DiscreteDirectionalWaveSpectrum spectrum,
    const int random_number_generator_seed);

FlatDiscreteDirectionalWaveSpectrum flatten(const DiscreteDirectionalWaveSpectrum& spectrum);

/**  Only select the most important spectrum components & create single vector
 *  No need to loop on all frequencies & all directions: we only select
 *  the most important ones (i.e. those representing a given ratio of the total
 *  energy in the spectrum.
 *  Returns: A flat spectrum (i.e. one where the freq & direct. loops have been unrolled)
 */
FlatDiscreteDirectionalWaveSpectrum filter(
    const FlatDiscreteDirectionalWaveSpectrum& spectrum,  //!< Spectrum to filter
    const double energy_ratio = 1.0  //!< Between 0 & 1: where should we cut off the spectra? 0 ->
                                     //!< Removes all rays, 1 -> Keeps all rays
);

/**
 *  Discretize a wave spectrum
 *  Infinite depth hypothesis (for the wave number)
 */
DiscreteDirectionalWaveSpectrum discretize(
    const WaveSpectralDensity& S,       //!< Frequency spectrum
    const WaveDirectionalSpreading& D,  //!< Spatial spectrum
    const double omega_min,             //!< Upper bound of the angular frequency range (in rad/s)
    const double omega_max,             //!< Upper bound of the angular frequency range (in rad/s)
    const size_t nfreq,                 //!< Number of frequencies in discrete spectrum
    const size_t ndir,                  //!< Number of directions in discrete spectrum
    const Stretching&
        stretching,  //!< Dilate z-axis to properly compute orbital velocities (delta-stretching)
    const bool equal_energy_bins,  //!< Choose omegas so the integral of S between two successive
                                   //!< omegas is constant
    const bool periodic = false,   //!< Make the wave field repeat over the sizes below
    const std::vector<double>& sizes = {}  //!< Repetition sizes in metres, largest first
);

/**
 *  Discretize a wave spectrum
 *  Finite depth hypothesis (for the wave number)
 */
DiscreteDirectionalWaveSpectrum discretize(
    const WaveSpectralDensity& S,       //!< Frequency spectrum
    const WaveDirectionalSpreading& D,  //!< Spatial spectrum
    const double omega_min,             //!< Upper bound of the angular frequency range (in rad/s)
    const double omega_max,             //!< Upper bound of the angular frequency range (in rad/s)
    const size_t nfreq,                 //!< Number of frequencies in discrete spectrum
    const size_t ndir,                  //!< Number of directions in discrete spectrum
    const double h,                     //!< Water depth (in meters)
    const Stretching&
        stretching,  //!< Dilate z-axis to properly compute orbital velocities (delta-stretching)
    const bool equal_energy_bins,  //!< Choose omegas so the integral of S between two successive
                                   //!< omegas is constant
    const bool periodic = false,   //!< Make the wave field repeat over the sizes below
    const std::vector<double>& sizes = {}  //!< Repetition sizes in metres, largest first
);

/**
 *  Calculates consecutive intervals where a function has constant area.
 * xs: Vector of strictly increasing abscissae
 * ys: Positive values of the function at each `xs`.
 * Returns: `x` a vector of abscissae between xmin and xmax (x[0] == xs[0] and
 * x[n-1] == xs[n-1] where n denotes the number of values in `xs` and `ys`).
 * If `f` denotes a function such that ys[i] = f(xs[i]), this function
 * returns a list of increasing `x`-values such that integrating f between x[i-1]
 * and x[i] will give a constant value, for each i between 1 and n-1.
 */
std::vector<double> equal_area_abscissae(
    const std::vector<double>& xs,  //!< Input abscissae at which the function is defined
    const std::vector<double>& ys   //!< Value of the function for each xs
);

/**
 * Calculates the cumulative integral using trapezoidal quadrature.
 * xs: Vector of strictly increasing abscissae.
 * ys: Positive values of the function at each `xs`.
 * Returns: For each x, integral of ys from xmin to x.
 */
std::vector<double> area_curve(const std::vector<double>& xs, const std::vector<double>& ys);

/**
 * Finds the abscissa at which the area curve has a given value.
 * This is not a simple linear interpolation because integrating half
 * of an interval does not necessarily give half the area.
 * xs: Abscissae at which the area curve is defined.
 * as: Area curve.
 * Returns: Abscissa at which the integral has the given value.
 */
double find_integration_bound_yielding_target_area(
    const double target_area,
    const std::vector<double>& xs,
    const std::vector<double>& ys,
    const std::vector<double>& as);

/**  Utility function used by the discretize function. Infinite depth approximation. This is
 * where the stretching is taken into account.
 *  Returns: Factor $f(k,z)$ such that $p_{\mbox{dyn}}=\rho g \eta_a f(k,z)$ (no unit),
 * infinite depth approximation
 */
double dynamic_pressure_factor(
    const double k,    //!< Wave number (in 1/m)
    const double z,    //!< z-position in the NED frame (in meters)
    const double eta,  //!< Wave elevation at (x,y) in the NED frame (in meters)
    const Stretching&
        stretching  //!< Dilate z-axis to properly compute orbital velocities (delta-stretching)
);

/**  Utility function used by the discretize function. Finite depth. This is where the
 * stretching is taken into account.
 *  Returns: Factor $f(k,z,h)$ such that $p_{\mbox{dyn}}=\rho g \eta_a f(k,z,h)$ (no unit),
 * finite depth.
 */
double dynamic_pressure_factor(
    const double k,    //!< Wave number (in 1/m)
    const double z,    //!< z-position in the NED frame (in meters)
    const double h,    //!< Average water depth (in meters)
    const double eta,  //!< Wave elevation at (x,y) in the NED frame (in meters)
    const Stretching&
        stretching  //!< Dilate z-axis to properly compute orbital velocities (delta-stretching)
);

/**  Utility function used by the discretize function. Finite depth.
 *  Returns: Factor $f(k,z,h)$ such that $p_{\mbox{dyn}}=\rho g \eta_a f(k,z,h)$ (no unit),
 * finite depth.
 */
double dynamic_pressure_factor_sh(
    const double k,    //!< Wave number (in 1/m)
    const double z,    //!< z-position in the NED frame (in meters)
    const double h,    //!< Average water depth (in meters)
    const double eta,  //!< Wave elevation at (x,y) in the NED frame (in meters)
    const Stretching&
        stretching  //!< Dilate z-axis to properly compute orbital velocities (delta-stretching)
);
