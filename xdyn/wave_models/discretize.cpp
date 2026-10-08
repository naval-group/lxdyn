#include "xdyn/wave_models/discretize.hpp"

#include <cmath>
#include <sstream>

#include <boost/random/mersenne_twister.hpp>
#include <boost/random/uniform_real_distribution.hpp>

#include "xdyn/exceptions/Diagnostic.hpp"
#include "xdyn/exceptions/InternalErrorException.hpp"
#include "xdyn/exceptions/InvalidInputException.hpp"
#include "xdyn/wave_models/Stretching.hpp"
#include "xdyn/wave_models/WaveDirectionalSpreading.hpp"
#include "xdyn/wave_models/WaveSpectralDensity.hpp"
#define PI M_PI
#include <algorithm>
#include <cmath>
#include <list>
#include <utility>

DiscreteDirectionalWaveSpectrum common(
    const WaveSpectralDensity& S,       //!< Frequency spectrum
    const WaveDirectionalSpreading& D,  //!< Spatial spectrum
    const double omega_min,             //!< Lower bound of the angular frequency range (in rad/s)
    const double omega_max,             //!< Upper bound of the angular frequency range (in rad/s)
    const size_t nfreq,                 //!< Number of frequencies in discrete spectrum
    const size_t ndir,                  //!< Number of directions in discrete spectrum
    const bool equal_energy_bins,  //!< Choose omegas so that integral of S between two successive
                                   //!< omegas is constant
    const bool periodic,           //!< Make the wave field repeat over the sizes below
    const std::vector<double>& sizes  //!< Repetition sizes in metres, largest first
);
DiscreteDirectionalWaveSpectrum common(
    const WaveSpectralDensity& S,       //!< Frequency spectrum
    const WaveDirectionalSpreading& D,  //!< Spatial spectrum
    const double omega_min,             //!< Lower bound of the angular frequency range (in rad/s)
    const double omega_max,             //!< Upper bound of the angular frequency range (in rad/s)
    const size_t nfreq,                 //!< Number of frequencies in discrete spectrum
    const size_t ndir,                  //!< Number of directions in discrete spectrum
    const bool equal_energy_bins,  //!< Choose omegas so that integral of S between two successive
                                   //!< omegas is constant
    const bool periodic,           //!< Make the wave field repeat over the sizes below
    const std::vector<double>& sizes  //!< Repetition sizes in metres, largest first
)
{
    DiscreteDirectionalWaveSpectrum ret;
    ret.omega =
        S.get_angular_frequencies(omega_min, omega_max, nfreq, equal_energy_bins, periodic, sizes);
    if (periodic) {
        // One frequency set per repetition size, so the sets overlap wherever the sizes share a
        // divisor: sort and drop the duplicates or those rays are counted twice.
        std::sort(ret.omega.begin(), ret.omega.end());
        const double eps = 1e-8;
        ret.omega.erase(
            std::unique(
                ret.omega.begin(),
                ret.omega.end(),
                [eps](const double a, const double b) { return std::abs(a - b) <= eps; }),
            ret.omega.end());
    }
    if (ndir == 0) {
        THROW(__PRETTY_FUNCTION__, InvalidInputException, "ndir == 0");
    }
    ret.psi = D.get_directions(ndir, periodic);
    ret.Si.reserve(ret.omega.size());
    ret.Dj.reserve(ret.psi.size());
    for (const auto omega : ret.omega)
        ret.Si.push_back(S(omega));
    for (const auto psi : ret.psi)
        ret.Dj.push_back(D(psi));
    return ret;
}

DiscreteDirectionalWaveSpectrum discretize(
    const WaveSpectralDensity& S,       //!< Frequency spectrum
    const WaveDirectionalSpreading& D,  //!< Spatial spectrum
    const double omega_min,             //!< Lower bound of the angular frequency range (in rad/s)
    const double omega_max,             //!< Upper bound of the angular frequency range (in rad/s)
    const size_t nfreq,                 //!< Number of frequencies in discrete spectrum
    const size_t ndir,                  //!< Number of directions in discrete spectrum
    const Stretching&
        stretching,  //!< Dilate z-axis to properly compute orbital velocities (delta-stretching)
    const bool equal_energy_bins,     //!< Choose omegas so the integral of S between two successive
                                      //!< omegas is constant
    const bool periodic,              //!< Make the wave field repeat over the sizes below
    const std::vector<double>& sizes  //!< Repetition sizes in metres, largest first
)
{
    DiscreteDirectionalWaveSpectrum ret =
        common(S, D, omega_min, omega_max, nfreq, ndir, equal_energy_bins, periodic, sizes);
    ret.k.reserve(ret.omega.size());
    for (const auto omega : ret.omega)
        ret.k.push_back(S.get_wave_number(omega));
    ret.pdyn_factor = [stretching](const double k, const double z, const double eta) {
        return dynamic_pressure_factor(k, z, eta, stretching);
    };
    ret.pdyn_factor_sh = [stretching](const double k, const double z, const double eta) {
        return dynamic_pressure_factor(k, z, eta, stretching);
    };
    return ret;
}

/**
 *  Discretize a wave spectrum
 *  Finite depth hypothesis (for the wave number)
 */
DiscreteDirectionalWaveSpectrum discretize(
    const WaveSpectralDensity& S,       //!< Frequency spectrum
    const WaveDirectionalSpreading& D,  //!< Spatial spectrum
    const double omega_min,             //!< Lower bound of the angular frequency range (in rad/s)
    const double omega_max,             //!< Upper bound of the angular frequency range (in rad/s)
    const size_t nfreq,                 //!< Number of frequencies in discrete spectrum
    const size_t ndir,                  //!< Number of directions in discrete spectrum
    const double h,                     //!< Water depth (in meters)
    const Stretching&
        stretching,  //!< Dilate z-axis to properly compute orbital velocities (delta-stretching)
    const bool equal_energy_bins,     //!< Choose omegas so the integral of S between two successive
                                      //!< omegas is constant
    const bool periodic,              //!< Make the wave field repeat over the sizes below
    const std::vector<double>& sizes  //!< Repetition sizes in metres, largest first
)
{
    DiscreteDirectionalWaveSpectrum ret =
        common(S, D, omega_min, omega_max, nfreq, ndir, equal_energy_bins, periodic, sizes);
    ret.k.reserve(ret.omega.size());
    for (const auto omega : ret.omega)
        ret.k.push_back(S.get_wave_number(omega, h));
    double highest_shallow_omega = 0;
    for (size_t i = 0; i < ret.k.size(); ++i) {
        if (ret.k.at(i) * h < PI / 10.)
            highest_shallow_omega = std::max(highest_shallow_omega, ret.omega.at(i));
    }
    if (highest_shallow_omega > 0) {
        std::ostringstream message;
        message << "the water depth (h = " << h
                << " m) is below a twentieth of the wave length for omega up to "
                << highest_shallow_omega
                << " rad/s: those components use the linear finite-depth model beyond its range.";
        xdyn::warn("wave spectrum depth", message.str());
    }
    ret.pdyn_factor = [h, stretching](const double k, const double z, const double eta) {
        return dynamic_pressure_factor(k, z, h, eta, stretching);
    };
    ret.pdyn_factor_sh = [h, stretching](const double k, const double z, const double eta) {
        return dynamic_pressure_factor_sh(k, z, h, eta, stretching);
    };
    return ret;
}

using ValIdx = std::pair<double, size_t>;
bool comparator(const ValIdx& l, const ValIdx& r);
bool comparator(const ValIdx& l, const ValIdx& r)
{
    return l.first > r.first;
}

DiscreteDirectionalWaveSpectrum add_constant_phases(
    DiscreteDirectionalWaveSpectrum spectrum,
    const double constant_phase)
{
    const size_t n = spectrum.Si.size();
    const size_t p = spectrum.Dj.size();
    if (n * p > 0) {
        spectrum.phase.resize(n);
        for (size_t i = 0; i < n; ++i) {
            spectrum.phase[i] = std::vector<double>(n, constant_phase);
        }
    }
    return spectrum;
}

DiscreteDirectionalWaveSpectrum add_random_phases(
    DiscreteDirectionalWaveSpectrum spectrum,
    const int random_number_generator_seed)
{
    const size_t n = spectrum.Si.size();
    const size_t p = spectrum.Dj.size();
    if (n * p > 0) {
        spectrum.phase.resize(n);
        boost::mt19937 rng((unsigned int)random_number_generator_seed);
        boost::random::uniform_real_distribution<double> generate_random_phase(0, 2 * PI);
        for (size_t i = 0; i < n; ++i) {
            spectrum.phase[i].resize(p);
            for (size_t j = 0; j < p; ++j) {
                spectrum.phase[i][j] = generate_random_phase(rng);
            }
        }
    }
    return spectrum;
}

/**
 * Returns: flattened spectrum
 * Note: We keep all components for the time being
 * If we filter and discard some rays, we should also take into account rao...
 */
FlatDiscreteDirectionalWaveSpectrum flatten(
    const DiscreteDirectionalWaveSpectrum& spectrum  //!< Spectrum to flatten
)
{
    FlatDiscreteDirectionalWaveSpectrum ret;
    spectrum.check_sizes();
    const size_t nOmega = spectrum.omega.size();
    const size_t nPsi = spectrum.psi.size();
    double domega = 1;
    double dpsi = 1;
    if (nOmega * nPsi > 0) {
        ret.phase.reserve(nOmega * nPsi);
    }
    for (size_t i = 0; i < nOmega; ++i) {
        if (nOmega > 1) {
            if (i == 0) {
                domega = (spectrum.omega.at(1) - spectrum.omega.at(0)) / 2;
            } else if (i == nOmega - 1) {
                domega = (spectrum.omega.at(nOmega - 1) - spectrum.omega.at(nOmega - 2)) / 2;
            } else {
                domega = (spectrum.omega.at(i) - spectrum.omega.at(i - 1)) / 2 +
                         (spectrum.omega.at(i + 1) - spectrum.omega.at(i)) / 2;
            }
        } else {
            domega = 1;
        }
        for (size_t j = 0; j < nPsi; ++j) {
            if (nPsi > 1) {
                if (j == 0) {
                    dpsi = (spectrum.psi.at(1) - spectrum.psi.at(0)) / 2;
                } else if (j == nPsi - 1) {
                    dpsi = (spectrum.psi.at(nPsi - 1) - spectrum.psi.at(nPsi - 2)) / 2;
                } else {
                    dpsi = (spectrum.psi.at(j) - spectrum.psi.at(j - 1)) / 2 +
                           (spectrum.psi.at(j + 1) - spectrum.psi.at(j)) / 2;
                }
            } else {
                dpsi = 1;
            }
            ret.k.push_back(spectrum.k[i]);
            ret.omega.push_back(spectrum.omega[i]);
            ret.psi.push_back(spectrum.psi[j]);
            ret.cos_psi.push_back(cos(spectrum.psi[j]));
            ret.sin_psi.push_back(sin(spectrum.psi[j]));
            const double s = spectrum.Si[i] * spectrum.Dj[j];
            ret.a.push_back(sqrt(2 * s * domega * dpsi));
            ret.phase.push_back(spectrum.phase.at(i).at(j));
        }
    }
    ret.pdyn_factor = spectrum.pdyn_factor;
    ret.pdyn_factor_sh = spectrum.pdyn_factor_sh;
    return ret;
}

/**
 * Only select the most important spectrum components & create single vector.
 * Output spectrum represents at least `ratio * Energy`
 *  No need to loop on all frequencies & all directions: we only select
 *  the most important ones (i.e. those representing a given ratio of the total
 *  energy in the spectrum).
 * Returns: A flat spectrum (i.e. one where the freq & direct. loops have been unrolled)
 */
FlatDiscreteDirectionalWaveSpectrum filter(
    const FlatDiscreteDirectionalWaveSpectrum& spectrum,  //!< Spectrum to filter
    const double ratio  //!< Between 0 & 1: where should we cut off the spectra?
)
{
    double S = 0;
    double a = 0;
    const size_t n = spectrum.omega.size();
    std::list<ValIdx> SiDj;
    FlatDiscreteDirectionalWaveSpectrum ret;
    ret.pdyn_factor = spectrum.pdyn_factor;
    ret.pdyn_factor_sh = spectrum.pdyn_factor_sh;
    for (size_t i = 0; i < n; ++i) {
        a = spectrum.a.at(i);
        S += a * a;
        SiDj.push_back(std::make_pair(a * a, i));
    }
    SiDj.sort(comparator);
    double cumsum = 0;
    const double max_energy = ratio * S;
    for (size_t i = 0; i < n; ++i) {
        if (cumsum >= max_energy)
            return ret;
        const ValIdx sidj = SiDj.front();
        SiDj.pop_front();
        cumsum += sidj.first;
        ret.a.push_back(spectrum.a.at(sidj.second));
        ret.omega.push_back(spectrum.omega.at(sidj.second));
        ret.psi.push_back(spectrum.psi.at(sidj.second));
        ret.cos_psi.push_back(spectrum.cos_psi.at(sidj.second));
        ret.sin_psi.push_back(spectrum.sin_psi.at(sidj.second));
        ret.k.push_back(spectrum.k.at(sidj.second));
    }
    return ret;
}

double dynamic_pressure_factor(
    const double k,    //!< Wave number (in 1/m)
    const double z,    //!< z-position in the NED frame (in meters)
    const double eta,  //!< Wave elevation at (x,y) in the NED frame (in meters) for stretching
    const Stretching&
        stretching  //!< Dilate z-axis to properly compute orbital velocities (delta-stretching)
)
{
    if (std::isnan(z)) {
        THROW(
            __PRETTY_FUNCTION__,
            InternalErrorException,
            "z (value to rescale, in meters) was NaN");
    }
    if (std::isnan(eta)) {
        THROW(__PRETTY_FUNCTION__, InternalErrorException, "eta (wave height, in meters) was NaN");
    }
    if (eta != 0 && z < eta)
        return 0;
    return exp(-k * stretching.rescaled_z(z, eta));
}

double dynamic_pressure_factor(
    const double k,    //!< Wave number (in 1/m)
    const double z,    //!< z-position in the NED frame (in meters)
    const double h,    //!< Average water depth (in meters)
    const double eta,  //!< Wave elevation at (x,y) in the NED frame (in meters) for stretching
    const Stretching&
        stretching  //!< Dilate z-axis to properly compute orbital velocities (delta-stretching)
)
{
    if (std::isnan(z)) {
        THROW(
            __PRETTY_FUNCTION__,
            InternalErrorException,
            "z (value to rescale, in meters) was NaN");
    }
    if (std::isnan(eta)) {
        THROW(__PRETTY_FUNCTION__, InternalErrorException, "eta (wave height, in meters) was NaN");
    }
    if (eta != 0 && z < eta)
        return 0;
    if (z > h)
        return 0;
    const double z_r = stretching.rescaled_z(z, eta);
    // cosh(k(h - z_r)) / cosh(kh), written to stay finite however large kh is
    return exp(-k * z_r) * (1 + exp(-2 * k * (h - z_r))) / (1 + exp(-2 * k * h));
}

std::vector<double> area_curve(const std::vector<double>& xs, const std::vector<double>& ys)
{
    const size_t n = xs.size();
    if (ys.size() != n) {
        THROW(
            __PRETTY_FUNCTION__,
            InvalidInputException,
            "xs and ys should have the same number of points.");
    }
    std::vector<double> ret(n, 0);
    for (size_t i = 0; i < n; ++i) {
        if (ys[i] < 0) {
            THROW(
                __PRETTY_FUNCTION__,
                InvalidInputException,
                "All values in ys should be positive.");
        }
        if (i > 0) {
            if (xs[i - 1] >= xs[i]) {
                THROW(
                    __PRETTY_FUNCTION__,
                    InvalidInputException,
                    "xs should be strictly increasing.");
            }
            ret[i] = ret[i - 1] + 0.5 * (ys[i] + ys[i - 1]) * (xs[i] - xs[i - 1]);
        }
    }
    return ret;
}

double find_integration_bound_yielding_target_area_on_a_segment(
    const double target_area,
    const double xa,
    const double xb,
    const double ya,
    const double yb);
double find_integration_bound_yielding_target_area_on_a_segment(
    const double target_area,
    const double xa,
    const double xb,
    const double ya,
    const double yb)
{
    const double alpha = (yb - ya) / (xb - xa);
    const double beta = ya - xa * alpha;
    if (alpha == 0) {
        return xa + target_area / beta;
    }
    const double delta = beta * beta + alpha * (alpha * xa * xa + 2 * beta * xa + 2 * target_area);
    return (std::sqrt(delta) - beta) / alpha;
}

double find_integration_bound_yielding_target_area(
    const double target_area,
    const std::vector<double>& xs,
    const std::vector<double>& ys,
    const std::vector<double>& as)
{
    for (size_t i = 1; i < xs.size(); ++i) {
        if ((target_area >= as.at(i - 1)) && (target_area <= as.at(i))) {
            return find_integration_bound_yielding_target_area_on_a_segment(
                target_area - as.at(i - 1),
                xs[i - 1],
                xs[i],
                ys[i - 1],
                ys[i]);
        }
    }
    return as.back();
}

std::vector<double> equal_area_abscissae(
    const std::vector<double>& xs,  //!< Input abscissae at which the function is defined
    const std::vector<double>& ys   //!< Value of the function for each xs
)
{
    const size_t n = xs.size();
    if (ys.size() != n) {
        THROW(
            __PRETTY_FUNCTION__,
            InvalidInputException,
            "xs and ys should have the same number of points.");
    }
    std::vector<double> ret = xs;
    if (n > 0) {
        const auto as = area_curve(xs, ys);
        const double target_area = as.back() / ((double)n - 1);
        for (size_t i = 1; i < n - 1; ++i) {
            ret[i] =
                find_integration_bound_yielding_target_area((double)i * target_area, xs, ys, as);
        }
    }
    return ret;
}

double dynamic_pressure_factor_sh(
    const double k,    //!< Wave number (in 1/m)
    const double z,    //!< z-position in the NED frame (in meters)
    const double h,    //!< Average water depth (in meters)
    const double eta,  //!< Wave elevation at (x,y) in the NED frame (in meters) for stretching
    const Stretching&
        stretching  //!< Dilate z-axis to properly compute orbital velocities (delta-stretching)
)
{
    if (eta != 0 && z < eta)
        return 0;
    if (z > h)
        return 0;
    const double z_r = stretching.rescaled_z(z, eta);
    // sinh(k(h - z_r)) / cosh(kh), written to stay finite however large kh is
    return exp(-k * z_r) * (1 - exp(-2 * k * (h - z_r))) / (1 + exp(-2 * k * h));
}
