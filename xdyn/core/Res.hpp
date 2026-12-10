#pragma once

#include <map>
#include <string>

#include "xdyn/core/StateLayout.hpp"

/**
 *  Stores simulation results (states & instant)
 *  This structure will be outputted at each simulation step.
 */
struct Res {
    Res();
    Res(const double t_, const StateType& x_);
    /// Instant at which the states correspond
    double t;
    /// Values of the states of the system
    StateType x;
    /// extra outputs from force models. Corresponds to 'extra_observations' in
    /// code/grpc/force.proto#L99
    std::map<std::string, double> extra_observations;
};
