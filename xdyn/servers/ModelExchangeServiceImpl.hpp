#pragma once

#include <grpcpp/grpcpp.h>

#include "model_exchange.grpc.pb.h"
#include "model_exchange.pb.h"
#include "xdyn/grpc/proto.hpp"
#include "xdyn/input/YamlSimServerInputs.hpp"
#include "xdyn/servers/XdynForME.hpp"
#include "xdyn/servers/gRPCChecks.hpp"
#include "xdyn/simulator_api/ErrorReporter.hpp"

YamlSimServerInputs from_grpc(
    grpc::ServerContext* context,
    const proto::ModelExchangeRequestEuler* request);
YamlSimServerInputs from_grpc(
    grpc::ServerContext* context,
    const proto::ModelExchangeRequestQuaternion* request);
grpc::Status to_grpc(
    grpc::ServerContext* context,
    const YamlState& state_derivatives,
    proto::ModelExchangeResponse* response);
template <typename Request>
void check_states_size(const Request* request);
template <>
void check_states_size<proto::ModelExchangeRequestEuler>(
    const proto::ModelExchangeRequestEuler* request);
template <>
void check_states_size<proto::ModelExchangeRequestQuaternion>(
    const proto::ModelExchangeRequestQuaternion* request);

class ModelExchangeServiceImpl final : public proto::ModelExchange::Service {
public:
    explicit ModelExchangeServiceImpl(const XdynForME& xdyn, ErrorReporter& error_outputter);
    grpc::Status dx_dt_quaternion(
        grpc::ServerContext* context,
        const proto::ModelExchangeRequestQuaternion* request,
        proto::ModelExchangeResponse* response) override;
    grpc::Status dx_dt_euler_321(
        grpc::ServerContext* context,
        const proto::ModelExchangeRequestEuler* request,
        proto::ModelExchangeResponse* response) override;

private:
    template <typename Request>
    grpc::Status dx_dt(
        grpc::ServerContext* context,
        const Request* request,
        proto::ModelExchangeResponse* response)
    {
        YamlState output;
        grpc::Status run_status;
        const std::function<void()> f =
            [&context, this, &request, &output, &response, &run_status]() {
                check_states_size(request);
                const YamlSimServerInputs inputs = from_grpc(context, request);
                output = simserver.handle(inputs);
                run_status = to_grpc(context, output, response);
            };
        error_outputter.run_and_report_errors(f);
        return to_gRPC_status(error_outputter);
    }
    XdynForME simserver;
    ErrorReporter& error_outputter;
};
