#pragma once

#include "ssc/macros.hpp"

#include "xdyn/force_models/ForceModel.hpp"

struct EnvironmentAndFrames;

/** Resistance curve given by interpolation table
 *
 * ResistanceCurveForceModelTest expected output
 */
class ResistanceCurveForceModel : public ForceModel {
public:
    struct Input {
        std::vector<double> Va;
        std::vector<double> R;
    };
    ResistanceCurveForceModel(
        const Input& data,
        const std::string& body_name,
        const EnvironmentAndFrames& env);
    ~ResistanceCurveForceModel() override;
    static Input parse(const std::string& yaml);
    Wrench get_force(
        const BodyStates& states,
        const double t,
        const EnvironmentAndFrames& env,
        const std::map<std::string, double>& commands) const override;
    static std::string model_name();

private:
    ResistanceCurveForceModel();
    class Impl;
    std::unique_ptr<Impl> pimpl;
};
