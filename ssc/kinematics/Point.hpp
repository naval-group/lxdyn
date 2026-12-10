#pragma once

#include <ostream>
#include <string>

#include <Eigen/Dense>

namespace ssc {
namespace kinematics {
class Point {
public:
    Point();
    explicit Point(const std::string& frame);
    Point(const std::string& frame, const Eigen::Vector3d& v);
    Point(const std::string& frame, const double x, const double y, const double z);
    Eigen::Vector3d operator-(const Point& P) const;
    Point operator+(const Point& P) const;

    Eigen::Vector3d v;
    inline double& x()
    {
        return v[0];
    }
    inline double& y()
    {
        return v[1];
    }
    inline double& z()
    {
        return v[2];
    }
    inline double x() const
    {
        return v[0];
    }
    inline double y() const
    {
        return v[1];
    }
    inline double z() const
    {
        return v[2];
    }
    std::string get_frame() const;

    void swap(Point& other) noexcept;

private:
    std::string frame;
};

std::ostream& operator<<(std::ostream& os, const Point& P);

void swap(Point& a, Point& b) noexcept;  // provide non-member for ADL
}  // namespace kinematics
}  // namespace ssc
