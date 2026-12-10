#pragma once

#include "ssc/data_source.hpp"

struct YamlTimeSeries;

/**  Reads data from YAML & builds an interpolation table per command.
 *  Returns: DataSource used to retrieve the commands of the controlled forces models at each
 * instant
 */
ssc::data_source::DataSource make_command_listener(const std::vector<YamlTimeSeries>& commands);

/**  Reads data from YAML & builds an interpolation table per setpoint.
 *  Returns: DataSource used to retrieve the setpoints of the controlled forces models at each
 * instant
 */
void add_setpoints_listener(
    ssc::data_source::DataSource& ds,
    const std::vector<YamlTimeSeries>& setpoints);
