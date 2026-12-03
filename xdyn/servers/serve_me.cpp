#include "xdyn/servers/serve_me.hpp"

#include <memory>

#include "xdyn/servers/JSONWebSocketServer.hpp"
#include "xdyn/servers/ModelExchangeServiceImpl.hpp"
#include "xdyn/servers/XdynForME.hpp"
#include "xdyn/servers/gRPCProtoBufServer.hpp"
#include "xdyn/simulator_api/ErrorReporter.hpp"
#include "xdyn/simulator_api/run.hpp"

void serve_me(const ModelExchangeServerOptions& options)
{
    validate(options);
    const auto yaml = set_assets_root_and_load_yaml(options.yaml_filenames, options.assets_path);
    XdynForME xdyn(yaml);
    if (options.grpc) {
        ErrorReporter error_outputter;
        gRPCProtoBufServer server(
            std::make_shared<ModelExchangeServiceImpl>(xdyn, error_outputter));
        server.start(options.port);
    } else {
        JSONWebSocketServer<XdynForME> server(xdyn, options.verbose);
        server.start(options.port, options.show_websocket_debug_information);
    }
}
