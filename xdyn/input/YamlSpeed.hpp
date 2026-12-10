#pragma once

#include <string>

struct YamlSpeed {
    YamlSpeed();
    std::string frame;
    double u{0};
    double v{0};
    double w{0};
    double p{0};
    double q{0};
    double r{0};
};
