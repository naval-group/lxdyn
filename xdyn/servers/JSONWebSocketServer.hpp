#pragma once

#include <cstdio>
#include <ctime>
#include <memory>
#include <string>

#include <boost/algorithm/string/replace.hpp>
#include <unistd.h>

#include "ssc/macros.hpp"
#include "ssc/websocket.hpp"

#include "xdyn/exceptions/Diagnostic.hpp"
#include "xdyn/servers/JSONSerializer.hpp"
#include "xdyn/servers/wait_for_stop.hpp"
#include "xdyn/simulator_api/ErrorReporter.hpp"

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

    void start(const short unsigned int port, const bool debug)
    {
        std::shared_ptr<ssc::websocket::Server> w =
            std::make_shared<ssc::websocket::Server>(handler, port, debug);
        wait_for_stop();
    }

private:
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
