#pragma once

#include <memory>
#include <string>

namespace ssc {
namespace kinematics {
class Transform;

/**
 *  Lazily computes the optimal transform between two reference frames.
 *  When user requests a transform between two frames:
 *           - Looks for it in the underlying internal DataSource object
 *           - If the corresponding transform wasn't found, see if it's the inverse of a known
 * transform
 *           - If it isn't, see if it can be computed using a PathComputer object.
 *           - Otherwise throw a KinematicsException.
 */
class Kinematics {
public:
    Kinematics();
    ~Kinematics();

    /**
     *  Adds a transform between two reference frames to *this
     */
    void add(
        const kinematics::Transform& transform_to_add  //!< Transform to add
    );

    /**
     *  Returns the transform from one frame to another (or throws a KinematicsException).
     *  Returns: Transform from from_frame to to_frame
     */
    kinematics::Transform get(
        const std::string& from_frame,  //!< Name of the start frame
        const std::string& to_frame     //!< Name of the end frame
    );

    bool has(const std::string& from_frame, const std::string& to_frame);

private:
    class Impl;
    std::unique_ptr<Impl> pimpl;
};

using KinematicsPtr = std::shared_ptr<Kinematics>;
}  // namespace kinematics
}  // namespace ssc
