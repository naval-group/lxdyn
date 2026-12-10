#pragma once

#include "xdyn/wind_models/WindMeanVelocityProfile.hpp"

class PowerLawWindVelocityProfile : public WindMeanVelocityProfile {
public:
    struct Input : public WindMeanVelocityProfile::Input {
        double alpha{};
        double z_ref{};
    };

    explicit PowerLawWindVelocityProfile(const Input& input);

    double get_wind_velocity(const double z) const override;
    static std::string model_name();
    static Input parse(const std::string& yaml_input);

private:
    double alpha;
    double z_ref;
};
