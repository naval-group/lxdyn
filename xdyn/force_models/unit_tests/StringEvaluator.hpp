#pragma once

#include <sstream>

#include "xdyn/force_models/maneuvering_grammar.hpp"

class StringEvaluator : public boost::static_visitor<> {
public:
    explicit StringEvaluator(std::stringstream& os);
    template <typename T>
    void operator()(const T&)
    {
        os << "NA";
    }

private:
    std::stringstream& os;
};

template <>
void StringEvaluator::operator()(const double& d);
template <>
void StringEvaluator::operator()(const maneuvering::Identifier& d);
template <>
void StringEvaluator::operator()(const maneuvering::Base& d);
template <>
void StringEvaluator::operator()(const maneuvering::Factor& d);
template <>
void StringEvaluator::operator()(const maneuvering::Term& d);
template <>
void StringEvaluator::operator()(const maneuvering::Expr& d);
template <>
void StringEvaluator::operator()(const maneuvering::FunctionCall& d);
template <>
void StringEvaluator::operator()(const maneuvering::Atom& d);
