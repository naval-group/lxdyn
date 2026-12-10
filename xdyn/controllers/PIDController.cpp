/*
 * PIDController.cpp
 *
 *  Created on: Fev, 12 2021
 *      Author: lincker
 */

#include "xdyn/controllers/PIDController.hpp"

#include "xdyn/exceptions/InvalidInputException.hpp"
#include "xdyn/yaml_parser/check_input_yaml.hpp"
#include "xdyn/yaml_parser/yaml_compat.h"

PIDController::PIDController(
    const double tstart,
    const double dt,
    const std::string& name_,
    const Input& input_)
    : Controller(tstart, dt, name_), input(input_)
{
}

std::vector<std::string> PIDController::get_command_names() const
{
    return {input.command_name};
}

PIDController::Input PIDController::parse(const std::string& yaml)
{
    Input input;
    YAML::Node node = YAML::Load(yaml);

    node["setpoint"] >> input.setpoint_name;
    node["command"] >> input.command_name;

    try {
        node["gains"]["Kp"] >> input.Kp;
        node["gains"]["Ki"] >> input.Ki;
        node["gains"]["Kd"] >> input.Kd;
    } catch (YAML::Exception& e) {
        THROW(
            __PRETTY_FUNCTION__,
            InvalidInputException,
            "Unable to parse 'gains': it should contain the sub-nodes "
            "'Kp', 'Ki' and 'Kd'.");
    }

    for (auto it = node["state weights"].begin(); it != node["state weights"].end(); ++it) {
        std::string key = "";
        it->first >> key;
        try {
            check_state_name(key);
            double value;
            node["state weights"][key] >> value;
            input.state_weights[key] = value;
        } catch (const InvalidInputException& e) {
            THROW(
                __PRETTY_FUNCTION__,
                InvalidInputException,
                "Something is wrong with the YAML, more specifically in the 'state weights' section. When parsing the '"
                    << key << "' state: " << e.get_message());
        } catch (const YAML::Exception& e) {
            THROW(
                __PRETTY_FUNCTION__,
                InvalidInputException,
                "Something is wrong with the YAML, more specifically in the 'state weights' section. When parsing the '"
                    << key << "' values: " << e.msg);
        }
    }
    return input;
}

/**
 * @brief Updates the controller output value in the datasource
 *
 * This method will be called by the "ssc::solver::DiscreteSystem::callback" method.
 * @param time Current simulation time (in seconds).
 * @param system The continuous system. Used to retrieve the continuous states.
 */
void PIDController::update_discrete_states(const double time, ssc::solver::ContinuousSystem& sys)
{
    const double command_value = compute_command(
        Controller::get_setpoint(sys, input.setpoint_name),
        get_measured_value(sys),
        time);
    Controller::set_discrete_state(sys, input.command_name, command_value);
}

/** \brief Gets the value of the controller measured input used by `compute_command` from the system
 * states
 */
double PIDController::get_measured_value(const ssc::solver::ContinuousSystem& sys) const
{
    double measured_state = 0;
    for (const auto& name_coeff : input.state_weights) {
        measured_state += name_coeff.second * Controller::get_system_output(sys, name_coeff.first);
    }
    return measured_state;
}

/** \brief Computes the command value from the input data, using a PID
 * controller algorithm.
 * https://en.wikipedia.org/wiki/PID_controller#Pseudocode
 */
double
PIDController::compute_command(const double setpoint, const double measured_value, const double t)
{
    const double error = setpoint - measured_value;
    double derivative_term = 0;

    // Proportional term
    const double proportional_term = input.Kp * error;

    if (initialized && t > previous_t) {
        // Integral term
        integral_term = integral_term + input.Ki * error * (t - previous_t);

        // Derivative term
        derivative_term = input.Kd * (error - previous_error) / (t - previous_t);
    }

    if (!initialized) {
        initialized = true;
    }

    // Store error and time for next time step
    previous_t = t;
    previous_error = error;

    return proportional_term + integral_term + derivative_term;
}
