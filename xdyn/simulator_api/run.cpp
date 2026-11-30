#include "xdyn/simulator_api/run.hpp"

#include <string>

#include "ssc/solver/Scheduler.hpp"
#include "ssc/text_file_reader.hpp"

#include "xdyn/core/AssetPath.hpp"
#include "xdyn/observers/ListOfObservers.hpp"
#include "xdyn/simulator_api/build_controllers.hpp"
#include "xdyn/simulator_api/build_observers_description.hpp"
#include "xdyn/simulator_api/simulator_api.hpp"
#include "xdyn/simulator_api/solvers.hpp"
#include "xdyn/yaml_parser/SimulatorYamlParser.hpp"

namespace {
void write_before_simulation(
    ListOfObservers& observers,
    const Sim& sys,
    const RunOptions& options,
    const std::string& yaml_input)
{
    for (auto o : observers.get()) {
        add_wave_spectra(o, sys);
        o->write_command_line_before_simulation(options.command_line);
        for (const auto& body : sys.get_bodies()) {
            const auto& states = body->get_states();
            o->write_before_simulation(
                states.mesh,
                DataAddressing({"meshes", states.name}, "mesh(" + states.name + ")"));
        }
        o->write_yaml_before_simulation(yaml_input);
    }
}
}  // namespace

std::string set_assets_root_and_load_yaml(
    const std::vector<std::string>& yaml_filenames,
    const std::string& assets_path)
{
    xdyn::set_assets_root(
        xdyn::assets_root(assets_path, xdyn::assets_root_from_environment(), yaml_filenames));
    return ssc::text_file_reader::TextFileReader(yaml_filenames).get_contents();
}

void run(const RunOptions& options)
{
    validate(options);
    const auto yaml = set_assets_root_and_load_yaml(options.yaml_filenames, options.assets_path);
    const auto input = SimulatorYamlParser(yaml).parse();
    auto sys = get_system(input, options.tstart);
    ssc::solver::Scheduler scheduler(options.tstart, options.tend, options.initial_timestep);
    const auto controllers = get_initialized_controllers(
        options.tstart,
        input.controllers,
        input.commands,
        scheduler,
        sys);
    ListOfObservers observers(build_observers_description(yaml));
    add_observers_from_cli(options, observers);
    write_before_simulation(observers, sys, options, yaml);
    solve(options.solver, sys, scheduler, observers, controllers);
}
