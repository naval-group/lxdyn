#pragma once

#include <websocketpp/config/asio_no_tls.hpp>
#include <websocketpp/server.hpp>
using WSServer = websocketpp::server<websocketpp::config::asio>;
using message_ptr = WSServer::message_ptr;

struct WebSocketMessageImpl {
    WSServer* server{};
    websocketpp::connection_hdl handle;
    message_ptr message;
};
