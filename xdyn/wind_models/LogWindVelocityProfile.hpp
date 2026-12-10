#pragma once

#include "xdyn/wind_models/WindMeanVelocityProfile.hpp"

class LogWindVelocityProfile : public WindMeanVelocityProfile {
public:
    struct Input : public WindMeanVelocityProfile::Input {
        double z0{};
        double z_ref{};
    };

    explicit LogWindVelocityProfile(const Input& input);

    double get_wind_velocity(const double z) const override;
    static std::string model_name();
    static Input parse(const std::string& yaml_input);

private:
    double z0;
    double z_ref;
};
