#include "xdyn/wave_models/PiersonMoskowitzSpectrum.hpp"

PiersonMoskowitzSpectrum::PiersonMoskowitzSpectrum(const double Hs_, const double Tp_)
    : JonswapSpectrum(Hs_, Tp_, 1)
{
}

WaveSpectralDensity* PiersonMoskowitzSpectrum::clone() const
{
    return new PiersonMoskowitzSpectrum(*this);
}
