#pragma once

#include <string>

#include "xdyn/core/Sim.hpp"

class ConfBuilder {
public:
    explicit ConfBuilder(const std::string& yaml_model);
    ConfBuilder(const std::string& yaml_model, const VectorOfVectorOfPoints& mesh);

    Sim sim;
    const double Tmax;
};
