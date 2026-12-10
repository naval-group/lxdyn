#pragma once

#include <array>
#include <utility>
#include <vector>

using line = std::array<double, 6>;
using Matrix = std::array<line, 6>;
using TimestampedMatrix = std::pair<double, Matrix>;
using TimestampedMatrices = std::vector<TimestampedMatrix>;

struct RAOData {
    RAOData() : values() {}
    std::vector<double> periods;
    std::vector<double> psi;
    std::array<std::vector<std::vector<double>>, 6> values;
};
