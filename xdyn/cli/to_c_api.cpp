#include "xdyn/cli/to_c_api.hpp"

namespace {
void point_at(const std::vector<std::string>& from, std::vector<const char*>& to)
{
    to.clear();
    for (const auto& s : from)
        to.push_back(s.c_str());
}

xdyn_server_options server_options(const ServerOptions& options, std::vector<const char*>& yaml)
{
    point_at(options.yaml_filenames, yaml);
    xdyn_server_options ret{};
    ret.yaml_filenames = yaml.data();
    ret.yaml_count = yaml.size();
    ret.assets_path = options.assets_path.c_str();
    ret.address = options.address.c_str();
    ret.port = options.port;
    ret.verbose = options.verbose;
    ret.websocket_debug = options.show_websocket_debug_information;
    ret.grpc = options.grpc;
    ret.debug = not(options.catch_exceptions);
    return ret;
}
}  // namespace

xdyn_run_options to_c_api(const RunOptions& options, std::vector<const char*>& yaml)
{
    point_at(options.yaml_filenames, yaml);
    xdyn_run_options ret{};
    ret.yaml_filenames = yaml.data();
    ret.yaml_count = yaml.size();
    ret.solver = options.solver.c_str();
    ret.output = options.output_filename.c_str();
    ret.wave_output = options.wave_output.c_str();
    ret.assets_path = options.assets_path.c_str();
    ret.dt = options.initial_timestep;
    ret.tstart = options.tstart;
    ret.tend = options.tend;
    ret.debug = not(options.catch_exceptions);
    return ret;
}

xdyn_cs_options to_c_api(const CoSimulationServerOptions& options, std::vector<const char*>& yaml)
{
    xdyn_cs_options ret{};
    ret.server = server_options(options, yaml);
    ret.solver = options.solver.c_str();
    ret.dt = options.initial_timestep;
    return ret;
}

xdyn_me_options to_c_api(const ModelExchangeServerOptions& options, std::vector<const char*>& yaml)
{
    xdyn_me_options ret{};
    ret.server = server_options(options, yaml);
    return ret;
}

xdyn_waves_options to_c_api(const WavesServerOptions& options, std::vector<const char*>& yaml)
{
    point_at(options.yaml_filenames, yaml);
    xdyn_waves_options ret{};
    ret.yaml_filenames = yaml.data();
    ret.yaml_count = yaml.size();
    ret.port = options.port;
    ret.debug = not(options.catch_exceptions);
    return ret;
}

xdyn_gz_options to_c_api(const GZOptions& options, std::vector<const char*>& yaml)
{
    point_at(options.yaml_files, yaml);
    xdyn_gz_options ret{};
    ret.yaml_filenames = yaml.data();
    ret.yaml_count = yaml.size();
    ret.stl_filename = options.stl_filename.c_str();
    ret.output_csv = options.output_csv_file.c_str();
    ret.dphi = options.dphi;
    ret.phi_max = options.phi_max;
    return ret;
}
