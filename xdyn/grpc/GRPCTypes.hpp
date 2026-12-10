#pragma once

#include <vector>

struct XYTs {
    std::vector<double> x;
    std::vector<double> y;
    double t;
};

struct XYZTs {
    std::vector<double> x;
    std::vector<double> y;
    std::vector<double> z;
    double t;
};

struct XYT {
    double x;
    double y;
    double t;
};

struct WaveRequest {
    XYTs elevations{};
    XYZTs dynamic_pressures{};
    XYZTs orbital_velocities{};
    XYT spectrum{};
    bool angular_frequencies_for_rao{};
    bool directions_for_rao{};
    bool need_spectrum{};
};
