#pragma once

#include <chrono>
#include <memory>
#include <thread>
// For handling Ctrl+C
#include <csignal>
#include <cstdio>
#include <memory>

#include <boost/algorithm/string/replace.hpp>
#include <unistd.h>

#include "ssc/macros.hpp"
#include "ssc/websocket.hpp"

#include "xdyn/exceptions/Diagnostic.hpp"
#include "xdyn/servers/JSONSerializer.hpp"
#include "xdyn/simulator_api/ErrorReporter.hpp"

static volatile sig_atomic_t stop;

#define ADDRESS "127.0.0.1"
#define WEBSOCKET_ADDRESS "ws://" ADDRESS
constexpr int WEBSOCKET_PORT = 1234;
#include <cstdio>
#include <ctime>
#include <string>

inline std::string current_date_time()
{
    time_t now = time(nullptr);
    struct tm tstruct{};
    char buf[80];
    tstruct = *localtime(&now);
    strftime(buf, sizeof(buf), "%Y-%m-%d %X", &tstruct);
    return buf;
}
template <class ServiceT>
class JSONWebSocketServer {
public:
    JSONWebSocketServer(const ServiceT& service, const bool verbose) : handler(service, verbose) {}
    virtual ~JSONWebSocketServer() = default;

    void start(const std::string& address, const short unsigned int port, const bool debug)
    {
        xdyn::info(
            "Starting websocket server on " + address + ":" + std::to_string(port) +
            " (press Ctrl+C to terminate)");
        std::shared_ptr<ssc::websocket::Server> w =
            std::make_shared<ssc::websocket::Server>(handler, port, debug);
        signal(SIGINT, stop_simulation);
        while (!stop) {
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }
        xdyn::info("Gracefully stopping the websocket server...");
    }

private:
    static void stop_simulation(int)
    {
        stop = 1;
    }

    class JSONHandler : public ssc::websocket::MessageHandler {
    public:
        JSONHandler(const ServiceT& simserver, const bool verbose_)
            : sim_server(simserver), verbose(verbose_)
        {
        }

        void operator()(const ssc::websocket::Message& msg) override
        {
            const std::string input_json = msg.get_payload();
            if (verbose) {
                xdyn::info(current_date_time() + " Received: " + input_json);
            }
            const auto f = [&input_json, this, &msg]() {
                SimServerInputs server_inputs(deserialize(input_json), sim_server.get_Tmax());
                const std::string output_json = serialize(sim_server.handle(server_inputs));
                if (verbose) {
                    xdyn::info(current_date_time() + " Sending: " + output_json);
                }
                msg.send_text(output_json);
            };
            error_outputter.run_and_report_errors(f);
            if (error_outputter.contains_errors()) {
                msg.send_text(replace_newlines_by_spaces(
                    std::string("{\"error\": \"") + error_outputter.get_message() + "\"}"));
            }
        }

    private:
        std::string replace_newlines_by_spaces(std::string str)
        {
            boost::replace_all(str, "\n", " ");
            return str;
        }
        ServiceT sim_server;
        const bool verbose;
        ErrorReporter error_outputter;
    };

    JSONHandler handler;
};
