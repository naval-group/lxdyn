#pragma once

#include <memory>

#include <grpcpp/grpcpp.h>

#include "ssc/macros.hpp"

#include "force.grpc.pb.h"
#include "force.pb.h"
#include "xdyn/core/EnvironmentAndFrames.hpp"
#include "xdyn/grpc/GRPCForceModel.hpp"
#include "xdyn/grpc/GRPCTypes.hpp"
#include "xdyn/grpc/proto.hpp"
#include "xdyn/wave_models/DiscreteDirectionalWaveSpectrum.hpp"

class HydroDBParser;
class ToGRPC {
public:
    explicit ToGRPC(const GRPCForceModel::Input& input_);
    proto::RequiredWaveInformationRequest from_required_wave_information(
        const double t,
        const double x,
        const double y,
        const double z,
        const std::string& instance_name) const;
    proto::SpectrumResponse* from_flat_discrete_directional_wave_spectra(
        const std::vector<FlatDiscreteDirectionalWaveSpectrum>& spectra) const;
    proto::WaveInformation* from_wave_information(
        const WaveRequest& wave_request,
        const double t,
        const EnvironmentAndFrames& env) const;
    proto::States* from_state(
        const BodyStates& state,
        const double max_history_length,
        const EnvironmentAndFrames& env) const;
    proto::ForceRequest from_force_request(
        proto::States* states,
        const std::map<std::string, double>& commands,
        proto::WaveInformation* wave_information,
        const std::string& instance_name,
        proto::FilteredStatesAndConvention* filtered_states_and_conventions) const;
    proto::SetForceParameterRequest from_yaml(
        const std::string& yaml,
        const std::string& body_name,
        const std::string& instance_name,
        const std::shared_ptr<HydroDBParser>& hydro_db_parser) const;
    proto::FilteredStatesAndConvention* from_filtered_states(
        const FilteredStates& filtered_states) const;

private:
    GRPCForceModel::Input input;
    ToGRPC();  // Disabled
};
