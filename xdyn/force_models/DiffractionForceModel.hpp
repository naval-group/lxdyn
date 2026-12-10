/*
 * DiffractionForceModel.hpp
 *
 */

#pragma once

#include "xdyn/force_models/AbstractRaoForceModel.hpp"

/** Diffraction forces
 */
class DiffractionForceModel : public AbstractRaoForceModel {
public:
    using Input = YamlRAO;
    DiffractionForceModel(
        const Input& data,
        const std::string& body_name,
        const EnvironmentAndFrames& env);
    DiffractionForceModel(
        const Input& data,
        const std::string& body_name,
        const EnvironmentAndFrames& env,
        const std::string& hdb_file_contents);
    static Input parse(const std::string& yaml);
    static std::string model_name();

private:
    DiffractionForceModel();
};
