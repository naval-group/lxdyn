#pragma once

#include "xdyn/mesh/GeometricTypes3d.hpp"

struct CenterOfMass {
    CenterOfMass(const EPoint& G_, const double v_);
    CenterOfMass& operator+=(const CenterOfMass& com);

    EPoint G;
    double volume;
    bool all_facets_are_in_same_plane;

private:
    CenterOfMass();
};
