#pragma once

#include <string>
#include <vector>

#include "xdyn/input/YamlOutput.hpp"
#include "xdyn/observers/ListOfObservers.hpp"

struct RunOptions;

std::vector<YamlOutput> build_observers_description(const std::string& yaml);

void add_observers_from_cli(const RunOptions& input_data, ListOfObservers& out);
void add_wave_spectra(ObserverPtr& observer, const Sim& sys);
