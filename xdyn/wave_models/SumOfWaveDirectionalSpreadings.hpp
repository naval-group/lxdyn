#pragma once

#include <memory>

#include "ssc/macros.hpp"

#include "xdyn/wave_models/WaveDirectionalSpreading.hpp"

/**
 *
 * SumOfWaveDirectionalSpreadingsTest expected output
 */
class SumOfWaveDirectionalSpreadings : public WaveDirectionalSpreading {
public:
    explicit SumOfWaveDirectionalSpreadings(const WaveDirectionalSpreading& s);
    SumOfWaveDirectionalSpreadings(
        const WaveDirectionalSpreading& s1,
        const WaveDirectionalSpreading& s2);
    explicit SumOfWaveDirectionalSpreadings(const std::vector<WaveDirectionalSpreading>& s);

    double operator()(const double psi) const override;
    WaveDirectionalSpreading* clone() const override;
    std::vector<double> get_directions(const size_t n, const bool periodic = false) const override;

private:
    SumOfWaveDirectionalSpreadings();  // Disabled
    std::vector<std::shared_ptr<WaveDirectionalSpreading>> terms;
};
