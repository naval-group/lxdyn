#include "xdyn/servers/gRPCProtoBufServer.hpp"

#include <chrono>
#include <sstream>

#include <grpcpp/grpcpp.h>

#include "xdyn/servers/wait_for_stop.hpp"

gRPCProtoBufServer::gRPCProtoBufServer(const std::shared_ptr<grpc::Service>& handler_)
    : handler(handler_)
{
}

void gRPCProtoBufServer::start(const short unsigned int port)
{
    std::stringstream ss;
    ss << "0.0.0.0:" << port;
    const std::string server_address = ss.str();
    grpc::ServerBuilder builder;
    builder.AddListeningPort(server_address, grpc::InsecureServerCredentials());
    builder.RegisterService(handler.get());
    std::unique_ptr<grpc::Server> server(builder.BuildAndStart());
    wait_for_stop();
    // A deadline, so an open stream cannot hold the shutdown.
    server->Shutdown(std::chrono::system_clock::now() + std::chrono::seconds(1));
}
