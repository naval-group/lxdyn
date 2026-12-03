#include "xdyn/servers/wait_for_stop.hpp"

#include <chrono>
#include <csignal>
#include <thread>

namespace {
volatile std::sig_atomic_t stop_requested = 0;

void request_stop(int)
{
    stop_requested = 1;
}
}  // namespace

void wait_for_stop()
{
    std::signal(SIGINT, request_stop);
    std::signal(SIGTERM, request_stop);
    while (stop_requested == 0) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}
