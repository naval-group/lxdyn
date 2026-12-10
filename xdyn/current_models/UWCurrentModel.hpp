/*
 * UWCurrentModel.hpp
 *
 * Base class for underwater current models, following the WindModel pattern.
 */

#pragma once

#include <memory>

#include <Eigen/Dense>

class UWCurrentModel;
using UWCurrentModelPtr = std::shared_ptr<UWCurrentModel>;

class UWCurrentModel {
public:
    virtual ~UWCurrentModel() = default;
    /**  wave_height: z of the free surface above the queried point, in NED (so positive down)
     */
    virtual Eigen::Vector3d get_UWCurrent(
        const Eigen::Vector3d& position,
        const double t,
        const double wave_height) const = 0;
};
