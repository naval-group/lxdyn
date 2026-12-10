#include "xdyn/wind_models/UniformWindVelocityProfile.hpp"

UniformWindVelocityProfile::UniformWindVelocityProfile(const Input& input)
    : WindMeanVelocityProfile(input)
{
}

std::string UniformWindVelocityProfile::model_name()
{
    return "uniform wind";
}

WindMeanVelocityProfile::Input UniformWindVelocityProfile::parse(const std::string& yaml_input)
{
    return WindMeanVelocityProfile::parse(yaml_input);
}

double UniformWindVelocityProfile::get_wind_velocity(const double) const
{
    return velocity;
}
