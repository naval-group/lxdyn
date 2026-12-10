#pragma once

struct YamlSimServerInputs;

#include <map>
#include <string>

#include "xdyn/core/State.hpp"
#include "xdyn/input/YamlController.hpp"

struct SimServerInputs {
    SimServerInputs(const YamlSimServerInputs& server_inputs, const double max_history_length);
    explicit SimServerInputs(const double Dt);
    double t;
    double Dt;
    StateType state_at_t;
    State state_history_except_last_point;
    State full_state_history;
    std::map<std::string, double> commands;
    std::vector<std::string> requested_output;
    std::vector<YamlController> controllers;

private:
    SimServerInputs();  // Disabled
};
