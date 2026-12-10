#pragma once

#include <grpcpp/grpcpp.h>

#include "ssc/kinematics.hpp"

#include "force.grpc.pb.h"
#include "force.pb.h"
#include "xdyn/grpc/GRPCTypes.hpp"

class FromGRPC {
public:
    WaveRequest to_wave_request(const RequiredWaveInformationResponse& response) const;
    ssc::kinematics::Vector6d to_force(const ForceResponse& response) const;
};
