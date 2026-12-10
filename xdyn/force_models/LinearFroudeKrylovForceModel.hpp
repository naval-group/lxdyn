/*
 * LinearFroudeKrylovForceModel.hpp
 *
 */

#pragma once

#include "xdyn/force_models/AbstractRaoForceModel.hpp"

/** Linear Froude-Krylov forces, from RAO
 *
 * LinearFroudeKrylovForceModelTest expected output
 */
class LinearFroudeKrylovForceModel : public AbstractRaoForceModel {
public:
    using Input = YamlRAO;
    LinearFroudeKrylovForceModel(
        const Input& data,
        const std::string& body_name,
        const EnvironmentAndFrames& env);
    LinearFroudeKrylovForceModel(
        const Input& data,
        const std::string& body_name,
        const EnvironmentAndFrames& env,
        const std::string& hdb_file_contents);
    static Input parse(const std::string& yaml);
    static std::string model_name();

private:
    LinearFroudeKrylovForceModel();
};
