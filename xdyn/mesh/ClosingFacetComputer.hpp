#pragma once

#include <cstdlib>
#include <map>
#include <optional>
#include <set>
#include <utility>
#include <vector>

#include <Eigen/Dense>

// Explicitly disabled efficient C++ flag so that the following line compiles
// error: 'class ClosingFacetComputer' has pointer data members [-Werror=effc++]
#pragma GCC diagnostic ignored "-Weffc++"

template <typename T, typename U>
bool has(const U& map_or_set, const T idx)
{
    if (map_or_set.find((unsigned long)idx) != map_or_set.end()) {
        return true;
    }
    return false;
}

class ClosingFacetComputer {
public:
    struct Contour {
        std::vector<size_t> edge_idx;
        std::vector<bool> reversed;
    };

    using Edge = std::pair<size_t, size_t>;
    using ListOfEdges = std::vector<Edge>;
    ClosingFacetComputer(
        const Eigen::Matrix3Xd& mesh,
        const ListOfEdges& edges,
        std::vector<size_t> index_of_relevant_edges = std::vector<size_t>());

    /**  Takes a list of edges on the surface & groups connected ones together
     *  Returns: A list of facets containing their constituting edges
     */
    static std::vector<std::vector<size_t>> group_connected_edges(
        const ListOfEdges& edges,
        std::vector<size_t> idx_of_relevant_edges = std::vector<size_t>());

    static std::map<size_t, std::set<size_t>> get_node_to_connected_edges(const ListOfEdges& edges);

    /**  Takes a list of edges on the surface & returns the list of unique nodes appearing in
     * them
     *  Returns: A list of node indexes, in the order in which they are use in the edges
     */
    static std::vector<size_t> extract_nodes(const ListOfEdges& edges);

    /**  Returns: Index of two nodes guaranteed to be on the frontier
     *   Uses the first node at minimal x value & the first node at maximal y value
     *            Won't work in all cases (in particular, for case 17)
     */
    std::pair<size_t, size_t> find_extreme_nodes() const;

    /**  Computes the angle between two edges
     */
    double angle_between_edges(
        const size_t idx_of_first_edge,
        const size_t idx_of_second_edge,
        const bool reverse = false) const;

    /**  Returns: All edges connected to the second node of an edge (except that edge, of course)
     */
    std::vector<size_t> edges_connected_to_second_node_of_edge(const size_t edge_idx) const;

    /**  Returns: All edges connected to the first node of an edge (except that edge, of course)
     */
    std::vector<size_t> edges_connected_to_first_node_of_edge(const size_t edge_idx) const;

    /**  Returns: Next edge in contour
     */
    // empty when the edge leads nowhere
    std::optional<size_t> next_edge(const size_t edge_idx, const bool reverse = false) const;

    /**  Returns: Index of two edges guaranteed to be on the contour
     */
    std::pair<size_t, size_t> extreme_edges() const;

    /**  Returns: Index of one edge containing given node & guaranteed to be on the contour
     */
    size_t extreme_edge(const size_t extreme_node) const;

    /**  Returns: Outside edges, in order.
     */
    Contour contour() const;
    /**  Returns: Outside edges, in order
     */
    Contour contour(size_t extreme_edge) const;

private:
    const Eigen::Matrix3Xd* mesh;
    ListOfEdges edges;
    std::vector<size_t> node_idx_in_mesh;
    std::map<size_t, std::set<size_t>> node_to_connected_edges;
    std::vector<size_t> original_edge_index;  //!< Edge index in original mesh
    double xmin{};
    double xmax{};
    double ymin{};
    double ymax{};

    struct ConnectedComponents {
        std::vector<int> component_idx_per_node;
        int nb_of_components{};
    };
    static std::vector<std::set<size_t>> get_edges_per_component(
        const ConnectedComponents& connected_components,
        const ListOfEdges& edges_);
    static ClosingFacetComputer::ConnectedComponents get_connected_components(
        const ListOfEdges& edges);

    bool need_to_reverse(const size_t first_edge, const size_t second_edge, const bool) const;
    bool keep_lowest_angle(const double x0, const double y0, const bool reverse) const;
    bool direct_orientation(const Contour& contour) const;
};
