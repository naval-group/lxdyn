#pragma once

#include <memory>
#include <string>

namespace ssc {
namespace kinematics {
class Transform;

/**
 *  \brief Lazily computes the optimal transform between two reference frames.
 *  \details When user requests a transform between two frames:
 *           - Looks for it in the underlying internal DataSource object
 *           - If the corresponding transform wasn't found, see if it's the inverse of a known
 * transform
 *           - If it isn't, see if it can be computed using a PathComputer object.
 *           - Otherwise throw a KinematicsException.
 *  \ingroup kinematics
 *  \section ex1 Example
 *  \snippet kinematics/unit_tests/src/KinematicsTests.cpp KinematicsTest example
 *  \section ex2 Expected output
 *  \snippet kinematics/unit_tests/src/KinematicsTests.cpp KinematicsTest expected output
 */
class Kinematics {
public:
    Kinematics();
    ~Kinematics();

    /**
     *  \brief Adds a transform between two reference frames to *this
     *  \snippet kinematics/unit_tests/src/KinematicsTests.cpp KinematicsTest add_example
     */
    void add(
        const kinematics::Transform& transform_to_add  //!< Transform to add
    );

    /**
     *  \brief Returns the transform from one frame to another (or throws a KinematicsException).
     *  \returns Transform from from_frame to to_frame
     *  \snippet kinematics/unit_tests/src/KinematicsTests.cpp KinematicsTest get_example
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
