/*
 * build_controllers.hpp
 */

#pragma once

#include <memory>
#include <vector>

#include "xdyn/input/YamlController.hpp"
#include "xdyn/input/YamlTimeSeries.hpp"

class Sim;
namespace ssc::solver {
class DiscreteSystem;
class Scheduler;
}  // namespace ssc::solver

/**  Builds the controllers `yaml_controllers` declares
 */
std::vector<std::shared_ptr<ssc::solver::DiscreteSystem>> build_controllers(
    const double tstart,
    const std::vector<YamlController>& yaml_controllers,
    const std::vector<YamlTimeSeries>& yaml_commands,
    Sim& sys);

/**  Builds the controllers, sets their first commands in `sys` and schedules their callbacks
 */
std::vector<std::shared_ptr<ssc::solver::DiscreteSystem>> get_initialized_controllers(
    const double tstart,
    const std::vector<YamlController>& yaml_controllers,
    const std::vector<YamlTimeSeries>& yaml_commands,
    ssc::solver::Scheduler& scheduler,
    Sim& sys);
