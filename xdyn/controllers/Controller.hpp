#pragma once

#include <string>

#include "ssc/solver/ContinuousSystem.hpp"
#include "ssc/solver/DiscreteSystem.hpp"

#include "xdyn/core/Sim.hpp"
/**
 * Constant step controller.
 *
 */
class Controller : public ssc::solver::DiscreteSystem {
public:
    Controller(const double date_of_first_call, const double dt, const std::string& name);

    /**
     * Get the list of all outputs (commands) computed by the controller.
     *
     */
    virtual std::vector<std::string> get_command_names() const = 0;
    std::vector<std::string> get_outputs() const override;
    std::string get_name() const override;

protected:
    /**
     * Sets a controller output value in the datasource
     *
     * This method will be called for each controller output by the "update_discrete_states" method.
     * system: The continuous system in which the discrete states will be updated.
     * command_name: The name of the datasource command that should be updated.
     * command_value: The value of the datasource command that should replace the previous
     * one.
     */
    void set_discrete_state(
        ssc::solver::ContinuousSystem& system,
        const std::string& command_name,
        const double command_value);

    /** Gets the value of the controller setpoint input used by `compute_command` from the
     * datasource
     */
    double get_setpoint(const ssc::solver::ContinuousSystem& sys, const std::string& setpoint_name)
        const;

    /** Gets the value of the system state used by the controller to compute its input
     */
    double get_system_output(
        const ssc::solver::ContinuousSystem& sys,
        const std::string& state_name) const;

private:
    /**
     * Updates the controller output value in the datasource
     *
     * This method will be called by the "ssc::solver::DiscreteSystem::callback" method.
     * time: Current simulation time (in seconds).
     * system: The continuous system. Used to retrieve the continuous states.
     */
    void update_discrete_states(const double time, ssc::solver::ContinuousSystem& system) override =
        0;
    std::string name;
};
