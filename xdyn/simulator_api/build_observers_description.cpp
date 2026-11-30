#include "xdyn/simulator_api/build_observers_description.hpp"

#include "xdyn/core/Sim.hpp"
#include "xdyn/hdf5/h5_tools.hpp"
#include "xdyn/mesh/stl_io_hdf5.hpp"
#include "xdyn/simulator_api/RunOptions.hpp"
#include "xdyn/yaml_parser/parse_output.hpp"

YamlOutput create_wave_observer_description(const RunOptions& input_data);
YamlOutput create_wave_observer_description(const RunOptions& input_data)
{
    YamlOutput o;
    o.data = {"waves", "spectra"};
    o.filename = input_data.wave_output;
    o.format = get_format_for_wave_observer(input_data.wave_output);
    return o;
}

void add_wave_spectra(ObserverPtr& observer, const Sim& sys)
{
    const auto env = sys.get_env();
    const auto w = env.w;
    if (w) {
        w->serialize_wave_spectra_before_simulation(observer);
    }
}

void add_observer_from_cli_dash_o_option(const RunOptions& input_data, ListOfObservers& out);
void add_observer_from_cli_dash_o_option(const RunOptions& input_data, ListOfObservers& out)
{
    YamlOutput description = build_YamlOutput_from_filename(input_data.output_filename);
    description.full_output = true;
    description.data.push_back("waves");
    description.data.push_back("spectra");
    description.data.push_back("mesh");
    description.data.push_back("yaml");
    description.data.push_back("command line");
    auto observer = ListOfObservers::parse_observer(description);
    out.add_observer(observer);
}

void add_observers_from_cli(const RunOptions& input_data, ListOfObservers& out)
{
    if (not(input_data.output_filename.empty())) {
        add_observer_from_cli_dash_o_option(input_data, out);
    }
    if (not(input_data.wave_output.empty())) {
        auto wave_observer =
            ListOfObservers::parse_observer(create_wave_observer_description(input_data));
        out.add_observer(wave_observer);
    }
}

std::vector<YamlOutput> build_observers_description(const std::string& yaml)
{
    auto out = parse_output(yaml);
    return out;
}
