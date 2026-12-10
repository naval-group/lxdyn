#pragma once

#include <Eigen/Dense>

namespace GZ {
using State = Eigen::Vector3d;

struct Resultant {
    Resultant();
    State state;
    double gz{0};
};
}  // namespace GZ
