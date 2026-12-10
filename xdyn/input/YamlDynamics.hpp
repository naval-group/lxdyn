#pragma once

#include "xdyn/input/YamlDynamics6x6Matrix.hpp"
#include "xdyn/input/YamlPoint.hpp"

struct YamlDynamics {
    YamlPoint centre_of_inertia;
    YamlDynamics6x6Matrix rigid_body_inertia;
    YamlDynamics6x6Matrix added_mass;
    YamlCoordinates hydrodynamic_forces_calculation_point_in_body_frame;
};
