#include "xdyn/core/Res.hpp"

Res::Res() : t(0) {}

Res::Res(const double t_, const StateType& x_) : t(t_), x(x_) {}
