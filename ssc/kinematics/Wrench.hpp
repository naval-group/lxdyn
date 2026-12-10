#pragma once

#include "ssc/kinematics/Point.hpp"

namespace ssc {
namespace kinematics {
class Transform;
using Vector6d = Eigen::Matrix<double, 6, 1>;
/**
 *  Stores a force & a torque, projected in a given reference frame.
 */
class Wrench {
public:
    Wrench();
    virtual ~Wrench() = default;
    explicit Wrench(const Point& P);
    Wrench(const Point& P, const Vector6d& v);
    Wrench(const Point& P, const Eigen::Vector3d& force, const Eigen::Vector3d& torque);

    void swap(Wrench& other) noexcept;

    /**
     *  Returns: The Point at which the Wrench is expressed
     */
    Point get_point() const;

    /**
     *  Returns: The reference frame in which the Wrench coordinates are expressed
     */
    std::string get_frame() const;

    Eigen::Vector3d force;
    Eigen::Vector3d torque;
    inline double& X()
    {
        return force[0];
    }
    inline double& Y()
    {
        return force[1];
    }
    inline double& Z()
    {
        return force[2];
    }
    inline double& K()
    {
        return torque[0];
    }
    inline double& M()
    {
        return torque[1];
    }
    inline double& N()
    {
        return torque[2];
    }
    inline double X() const
    {
        return force[0];
    }
    inline double Y() const
    {
        return force[1];
    }
    inline double Z() const
    {
        return force[2];
    }
    inline double K() const
    {
        return torque[0];
    }
    inline double M() const
    {
        return torque[1];
    }
    inline double N() const
    {
        return torque[2];
    }

    Wrench operator+(const Wrench& rhs) const;
    Wrench operator-(const Wrench& rhs) const;

    /**
     *  Transports the wrench to a new point in the same frame.
     *  Only translation, no rotation involved.
     *  Returns: Wrench at new point.
     */
    Wrench change_point_of_application(
        const Point& Q  //!< New point of application
    ) const;

    /**
     *  Expresses the wrench in a new frame, without changing the point of application
     *  Only rotation, no translation involved.
     *  Returns: Wrench at same point, but expressed in a new frame.
     */
    Wrench change_frame_but_keep_ref_point(
        const kinematics::Transform& T  //!< Transform from current frame to new frame
    ) const;

    /**
     *  Expresses the wrench in a new frame, using the new origin as point of application
     *  Rotation + translation. Please note that the order is not important, as
     *  RT + AB x RF = RT + RF x BA = R (T + F x BA) = R (T + AB x F)
     *  Returns: Wrench expressed in a new frame & moved to a new point.
     */
    Wrench change_ref_point_then_change_frame(
        const kinematics::Transform& T  //!< Transform from current frame to new frame
    ) const;

    /**
     *  Converts to an Eigen::Vector6d
     *  Order is: [X,Y,Z,K,M,N]
     */
    Eigen::Matrix<double, 6, 1> to_vector() const;

    /**
     *  Multiply all components by a scalar
     */
    Wrench operator*(const double lambda  //!< Scalar with which we wish to multiply
    ) const;

protected:
    Point P;  // Point of application
};

std::ostream& operator<<(std::ostream& os, const Wrench& w);

Wrench operator*(const double lambda, const Wrench& w);
}  // namespace kinematics
}  // namespace ssc
