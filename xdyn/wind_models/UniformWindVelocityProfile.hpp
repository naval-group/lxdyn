#pragma once

#include <string>

#include <Eigen/Dense>

#include "xdyn/wind_models/WindMeanVelocityProfile.hpp"

class UniformWindVelocityProfile : public WindMeanVelocityProfile {
public:
    explicit UniformWindVelocityProfile(const Input& input);

    double get_wind_velocity(const double z) const override;
    static std::string model_name();
    static Input parse(const std::string& yaml_input);
};
