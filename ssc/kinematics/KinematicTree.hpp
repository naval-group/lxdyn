#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace ssc {
namespace kinematics {
using PathType = std::vector<std::pair<std::string, std::string>>;

/**
 *  Computes the shortest Transform path between two reference frames.
 *  Uses boost::graph's implementation of Dijkstra's algorithm. The tree is an undirected
 * graph.
 */
class KinematicTree {
public:
    KinematicTree();
    /**
     *  Adds a connection between two (existing or non-existing) nodes in the kinematic tree
     */
    void add(
        const std::string& frame_A,  //!< First frame to connect
        const std::string& frame_B   //!< Second frame to connect
    );

    /**
     *  Computes the shortest path between two reference frames
     *  Uses Dijkstra's algorithm
     *  Returns: Vector of links (pairs of nodes) from frame_A to frame_B.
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
