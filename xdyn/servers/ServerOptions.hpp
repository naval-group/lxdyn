#pragma once

#include <string>
#include <vector>

struct ServerOptions {
    std::vector<std::string> yaml_filenames;
    std::string assets_path;
    bool catch_exceptions{false};
    short unsigned int port{0};
    bool verbose{false};
    bool show_websocket_debug_information{false};
    bool grpc{false};
};

struct CoSimulationServerOptions : ServerOptions {
    std::string solver{"rk4"};
    double initial_timestep{0};
};

struct ModelExchangeServerOptions : ServerOptions {};

void validate(const CoSimulationServerOptions& options);
void validate(const ModelExchangeServerOptions& options);
void validate_port(const short unsigned int port);

// without a YAML file, the server serves a built-in sea
struct WavesServerOptions {
    std::vector<std::string> yaml_filenames;
    short unsigned int port{50051};
    bool catch_exceptions{false};
};

void validate(const WavesServerOptions& options);
