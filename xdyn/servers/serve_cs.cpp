#include "xdyn/servers/serve_cs.hpp"

#include <memory>

#include "xdyn/servers/CosimulationServiceImpl.hpp"
#include "xdyn/servers/JSONWebSocketServer.hpp"
#include "xdyn/servers/XdynForCS.hpp"
#include "xdyn/servers/gRPCProtoBufServer.hpp"
#include "xdyn/simulator_api/ErrorReporter.hpp"
#include "xdyn/simulator_api/run.hpp"

void serve_cs(const CoSimulationServerOptions& options)
{
    validate(options);
    const auto yaml = set_assets_root_and_load_yaml(options.yaml_filenames, options.assets_path);
    XdynForCS xdyn(yaml, options.solver, options.initial_timestep);
    if (options.grpc) {
        ErrorReporter error_outputter;
        gRPCProtoBufServer server(std::make_shared<CosimulationServiceImpl>(xdyn, error_outputter));
        server.start(options.port);
    } else {
        JSONWebSocketServer<XdynForCS> server(xdyn, options.verbose);
        server.start(options.port, options.show_websocket_debug_information);
    }
}
