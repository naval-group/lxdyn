#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace ssc {
namespace kinematics {
using PathType = std::vector<std::pair<std::string, std::string>>;

/**
 *  \brief Computes the shortest Transform path between two reference frames.
 *  \details Uses boost::graph's implementation of Dijkstra's algorithm. The tree is an undirected
 * graph.
 *  \ingroup kinematics
 *  \section ex1 Example
 *  \snippet kinematics/unit_tests/src/KinematicTreeTest.cpp KinematicsTreeTest example
 *  \section ex2 Expected output
 *  \snippet kinematics/unit_tests/src/KinematicTreeTest.cpp KinematicsTreeTest expected output
 */
class KinematicTree {
public:
    KinematicTree();
    /**
     *  \brief Adds a connection between two (existing or non-existing) nodes in the kinematic tree
     *  \snippet kinematics/unit_tests/src/KinematicTreeTest.cpp KinematicsTreeTest add_example
     */
    void add(
        const std::string& frame_A,  //!< First frame to connect
        const std::string& frame_B   //!< Second frame to connect
    );

    /**
     *  \brief Computes the shortest path between two reference frames
     *  \details Uses Dijkstra's algorithm
     *  \returns Vector of links (pairs of nodes) from frame_A to frame_B.
     *  \snippet kinematics/unit_tests/src/KinematicTreeTest.cpp KinematicTreeTest get_path_example
     */
    PathType get_path(
        const std::string& frame_A,  //!< First node in the path
        const std::string& frame_B   //!< Last node in the path
    );

    bool connected(const std::string& frame_A, const std::string& frame_B);

private:
    class Impl;
    std::shared_ptr<Impl> pimpl;
};
}  // namespace kinematics
}  // namespace ssc
