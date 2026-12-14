#pragma once

#include <string>
#include <vector>

#include <grpcpp/grpcpp.h>

#include "wave_types.pb.h"
#include "xdyn/grpc/proto.hpp"
#include "xdyn/wave_models/DiscreteDirectionalWaveSpectrum.hpp"

void flat_spectrum_response_from_vector_of_flat_discrete_directional_wave_spectra(
    const std::vector<FlatDiscreteDirectionalWaveSpectrum>& spectra,
    proto::SpectrumResponse* spectrum_response);
void copy_from_double_vector(
    const std::vector<double>& origin,
    ::google::protobuf::RepeatedField<double>* destination);
void copy_from_string_vector(
    const std::vector<std::string>& origin,
    ::google::protobuf::RepeatedPtrField<std::string>* destination);
