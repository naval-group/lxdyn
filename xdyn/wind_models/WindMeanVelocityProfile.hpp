#pragma once

#include <memory>
#include <optional>
#include <string>

#include <Eigen/Dense>

#include "xdyn/input/YamlModel.hpp"
#include "xdyn/wind_models/WindModel.hpp"

class WindMeanVelocityProfile;
using WindMeanVelocityProfilePtr = std::shared_ptr<WindMeanVelocityProfile>;
using WindMeanVelocityProfileParser =
    std::function<std::optional<WindMeanVelocityProfilePtr>(const YamlModel& yaml)>;

class WindMeanVelocityProfile : public WindModel {
public:
    struct Input {
        double velocity{};
        double direction{};
    };

    explicit WindMeanVelocityProfile(const Input& input);

    Eigen::Vector3d get_wind(const Eigen::Vector3d& position, const double t) const override;
    virtual double get_wind_velocity(const double z) const = 0;
    static Input parse(const std::string& yaml_input);

protected:
    double velocity;

private:
    Eigen::Vector3d direction;
};
