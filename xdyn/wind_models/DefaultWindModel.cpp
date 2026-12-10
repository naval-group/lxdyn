#include "xdyn/wind_models/DefaultWindModel.hpp"

DefaultWindModel::DefaultWindModel(int) {}

std::string DefaultWindModel::model_name()
{
    return "no wind";
}

int DefaultWindModel::parse(const std::string&)
{
    return 0;
}

Eigen::Vector3d DefaultWindModel::get_wind(const Eigen::Vector3d&, const double) const
{
    return Eigen::Vector3d::Zero();
}
