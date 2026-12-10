/*
 * KtKqForceModel.hpp
 *
 *  Created on: Jun 27, 2015
 *      Author: cady
 */

#pragma once

#include "xdyn/force_models/AbstractWageningen.hpp"

/** \details This class was created to
 *  \addtogroup module
 *  \ingroup module
 *  \section ex1 Example
 *  \snippet module/unit_tests/KtKqForceModelTest.cpp KtKqForceModelTest example
 *  \section ex2 Expected output
 *  \snippet module/unit_tests/KtKqForceModelTest.cpp KtKqForceModelTest expected output
 */
class KtKqForceModel : public AbstractWageningen {
public:
    struct Input : public AbstractWageningen::Input {
        std::vector<double> J;
        std::vector<double> Kt;
        std::vector<double> Kq;
    };
    KtKqForceModel(
        const Input& input,
        const std::string& body_name,
        const EnvironmentAndFrames& env);
    ~KtKqForceModel() override;
    static Input parse(const std::string& yaml);

    double get_Kt(const std::map<std::string, double>& commands, const double J) const override;
    double get_Kq(const std::map<std::string, double>& commands, const double J) const override;

    static std::string model_name();

private:
    class Impl;
    std::unique_ptr<Impl> pimpl;
};
