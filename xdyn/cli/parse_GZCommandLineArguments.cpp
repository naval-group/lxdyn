#include "xdyn/cli/parse_GZCommandLineArguments.hpp"

#include <iostream>
#include <string>
#include <vector>

#include "xdyn/cli/display_command_line_arguments.hpp"

po::options_description gz_options(GZOptions& input_data)
{
    po::options_description desc("Options");
    desc.add_options()("help,h", "Show this help message")(
        "yml,y",
        po::value<std::vector<std::string>>(&input_data.yaml_files),
        "Path(s) to the YAML file(s)")(
        "stl,s",
        po::value<std::string>(&input_data.stl_filename),
        "Path to the STL file")(
        "dphi",
        po::value<double>(&input_data.dphi),
        "Roll angle step (in degrees)")(
        "phi_max",
        po::value<double>(&input_data.phi_max),
        "Maximum roll angle (in degrees)")(
        "csv,c",
        po::value<std::string>(&input_data.output_csv_file)->default_value(""),
        "Name of the output CSV file (optional)");
    return desc;
}

bool get_input_data(int argc, char** argv, GZOptions& input_data)
{
    const po::options_description desc = gz_options(input_data);
    if (argc == 1 or parse_input(argc, argv, desc).help) {
        print_usage(std::cout, desc, argv[0], "Righting lever curve computer");
        return false;
    }
    return true;
}
