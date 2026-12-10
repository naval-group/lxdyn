#pragma once

#include "xdyn/force_models/AbstractWageningen.hpp"

/** This class was created to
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
