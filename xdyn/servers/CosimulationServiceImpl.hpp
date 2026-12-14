#pragma once

#include <grpcpp/grpcpp.h>

#include "cosimulation.grpc.pb.h"
#include "cosimulation.pb.h"
#include "xdyn/grpc/proto.hpp"
#include "xdyn/input/YamlSimServerInputs.hpp"
#include "xdyn/servers/XdynForCS.hpp"
#include "xdyn/servers/gRPCChecks.hpp"
#include "xdyn/simulator_api/ErrorReporter.hpp"

template <typename Request>
void check_states_size(const Request* request);
template <>
void check_states_size<proto::CosimulationRequestEuler>(
    const proto::CosimulationRequestEuler* request);
template <>
void check_states_size<proto::CosimulationRequestQuaternion>(
    const proto::CosimulationRequestQuaternion* request);
YamlSimServerInputs from_grpc(
    grpc::ServerContext* context,
    const proto::CosimulationRequestEuler* request);
YamlSimServerInputs from_grpc(
    grpc::ServerContext* context,
    const proto::CosimulationRequestQuaternion* request);
grpc::Status to_grpc(
    grpc::ServerContext* context,
    const std::vector<YamlState>& res,
    proto::CosimulationResponse* response);

class CosimulationServiceImpl final : public proto::Cosimulation::Service {
public:
    explicit CosimulationServiceImpl(const XdynForCS& simserver, ErrorReporter& outputter);
    grpc::Status step_quaternion(
        grpc::ServerContext* context,
        const proto::CosimulationRequestQuaternion* request,
        proto::CosimulationResponse* response) override;
    grpc::Status step_euler_321(
        grpc::ServerContext* context,
        const proto::CosimulationRequestEuler* request,
        proto::CosimulationResponse* response) override;

private:
    template <typename Request>
    grpc::Status step(
        grpc::ServerContext* context,
        const Request* request,
        proto::CosimulationResponse* response)
    {
        std::vector<YamlState> output;
        grpc::Status run_status;
        const std::function<void()> f =
            [&context, this, &request, &output, &run_status, &response]() {
                check_states_size(request);
                const YamlSimServerInputs inputs = from_grpc(context, request);
                output = simserver.handle(inputs);
                run_status = to_grpc(context, output, response);
            };
        error_outputter.run_and_report_errors(f);
        return to_gRPC_status(error_outputter);
    }
    XdynForCS simserver;
    ErrorReporter& error_outputter;
};
