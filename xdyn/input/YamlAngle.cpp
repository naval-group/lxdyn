#include "xdyn/input/YamlAngle.hpp"

YamlAngle::YamlAngle() : phi(0), theta(0), psi(0) {}

YamlAngle::YamlAngle(const double phi_, const double theta_, const double psi_)
    : phi(phi_), theta(theta_), psi(psi_)
{
}
