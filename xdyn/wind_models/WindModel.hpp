#pragma once

#include <memory>

#include <Eigen/Dense>

class WindModel;
using WindModelPtr = std::shared_ptr<WindModel>;

class WindModel {
public:
    virtual ~WindModel() = default;
    virtual Eigen::Vector3d get_wind(const Eigen::Vector3d& position, const double t) const = 0;
};
