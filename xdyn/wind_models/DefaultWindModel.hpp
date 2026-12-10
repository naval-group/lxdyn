#pragma once

#include <string>

#include "xdyn/wind_models/WindModel.hpp"

class DefaultWindModel : public WindModel {
public:
    explicit DefaultWindModel(int);  // Constructor argument is a dummy in order to be able to call
                                     // DefaultWindModel(DefaultWindModel::parse(...)) from parser

    Eigen::Vector3d get_wind(const Eigen::Vector3d& position, const double t) const override;

    static std::string model_name();
    static int parse(const std::string&);
};
