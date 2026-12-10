#pragma once

struct YamlCoordinates {
    YamlCoordinates();
    YamlCoordinates(const double x, const double y, const double z);
    virtual ~YamlCoordinates() = default;
    double x;
    double y;
    double z;
};
