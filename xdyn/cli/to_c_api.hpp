#pragma once

#include <string>
#include <vector>

#include "xdyn/c_api/xdyn.h"
#include "xdyn/gz_curves/gz.hpp"
#include "xdyn/servers/ServerOptions.hpp"
#include "xdyn/simulator_api/RunOptions.hpp"

// The C options borrow the strings of `options` and the array in `yaml`, which outlive the call.
xdyn_run_options to_c_api(const RunOptions& options, std::vector<const char*>& yaml);
xdyn_cs_options to_c_api(const CoSimulationServerOptions& options, std::vector<const char*>& yaml);
xdyn_me_options to_c_api(const ModelExchangeServerOptions& options, std::vector<const char*>& yaml);
xdyn_waves_options to_c_api(const WavesServerOptions& options, std::vector<const char*>& yaml);
xdyn_gz_options to_c_api(const GZOptions& options, std::vector<const char*>& yaml);
