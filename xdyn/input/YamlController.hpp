#pragma once

#include <string>

/** \brief Stores the controller parameters used to generate a command for a controlled force
 */
struct YamlController {
    /// Type of the controller (PID, gRPC, CSV)
    std::string type;
    /// Time step of the discrete system
    double dt{};
    /// Name of the controller instance (so we can reference it in the outputs section)
    std::string name;
    /// All other fields that are spectific to the controller type
    std::string rest_of_the_yaml;
};
