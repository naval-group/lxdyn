#pragma once

#include "xdyn/mesh/GeometricTypes3d.hpp"
#include "xdyn/mesh/MeshIntersector.hpp"

/**
 *  Returns the polygon's unit normal vector
 *  Assumes the points are in the same plane & are given in direct order (right-hand rule)
 *  Returns: A unit vector orthogonal to the plane in which the polygon lies, & oriented by the
 * right-hand rule (if oriented_clockwise==false)
 */
Eigen::Vector3d unit_normal(
    const Matrix3x& polygon  //!< Polygon for which the unit normal vector is computed
);

/**
 *  Returns the polygon's unit normal vector
 *  Assumes the points are in the same plane & are given in direct order (right-hand rule)
 *  Returns: A unit vector orthogonal to the plane in which the polygon lies, & oriented by the
 * right-hand rule (if oriented_clockwise==false)
 */
Eigen::Vector3d unit_normal(
    const Matrix3x& polygon,  //!< Polygon for which the unit normal vector is computed
    const std::vector<size_t>& vertex_index);

/**
 *  Computes the iso-braycenter of a list of points
 *  Returns: The iso-barycenter of the points
 */
Eigen::Vector3d barycenter(
    const Matrix3x& points  //!< List of points
);
/**
 *  Computes the barycenter of a polygon given by vertex index.
 *  Decomposes the polygon in triangles & sums the areas
 */
Eigen::Vector3d barycenter(const Matrix3x& p, const std::vector<size_t>& vertex_index);

/**  Computes the iso-braycenter of a list of points
 *  Returns: The iso-barycenter of the points
 */
Eigen::Vector3d barycenter(
    const VectorOfVectorOfPoints& points  //!< List of points
);

/**
 *  Computes the area of a polygon.
 *  Decomposes the polygon in triangles & sums the areas
 *  Returns: The area of the polygon
 */
double area(
    const Matrix3x& polygon  //!< Polygon for which the area is computed
);

/**
 *  Computes the area of a polygon given by vertex index.
 *  Decomposes the polygon in triangles & sums the areas
 */
double area(const Matrix3x& points, const std::vector<size_t>& vertex_index);

/**
 *  Calculates the area of a triangle
 */
double area(
    const Matrix3x& points,  //!< Matrix containing (amongst others), the points of interest
    const int idxA,          //!< Index of the column containing the first point
    const int idxB,          //!< Index of the column containing the second point
    const int idxC           //!< Index of the column containing the third point
);

/**
 *  Computes the position of the centre of gravity of a polygon
 */
Eigen::Vector3d centre_of_gravity(
    const Matrix3x& polygon  //!< Polygon we wish to compute the centre of gravity of
);

/**  Computes the position of the centre of gravity of a polygon
 */
Eigen::Vector3d centre_of_gravity(const Matrix3x& polygon, const std::vector<size_t>& vertex_index);

/**  Convert a VectorOfPoints to an Eigen::Matrix3s
 *  Each line corresponds to a coordinate & each column to a point.
 */
Matrix3x convert(
    const VectorOfPoints& v  //!< Points to convert
);

/**  Determines if the facet normal vector (oriented by the right-hand rule) is facing
 * inwards (WRT the reference point)
 *  Returns: True if the normal is oriented inwards, false otherwise
 */
bool oriented_inwards(
    const VectorOfPoints& v,  //!< Points in mesh
    const EPoint& O           //!< Point inside the volume (eg. its centre of gravity)
);

/**  Determines for each facet if the normal is oriented inwards (WRT the reference point)
 *  Returns: True all facets in the mesh are oriented inwards,
 *           false if all facets are oriented outwards, prints a warning to stderr otherwise.
 */
bool check_oriented_inwards(
    const VectorOfVectorOfPoints& v,  //!< Points in mesh
    const EPoint& O                   //!< Point inside the volume (eg. its centre of gravity)
);

/**  Compute the inertia matrix for a triangular facet versus an inertia frame, divided by
 * triangle area; the return inertia is w.r.t. frame orientation in which vertices are expressed;
 *  assume that first 2 axis of inertia frame are parallel to the facet, and that 3rd axis is
 * orthogonal to the facet The inertia of the triangle is same as if 1/3 of area was concentrated on
 * each side mid point.
 *  See Remarques sur la géométrie du triangle, E Cesaro, Nouvelles annales de mathématiques 3e
 * série, tome 6 (1887), p. 215-242 <http://www.numdam.org/item?id=NAM_1887_3_6__215_1>
 */
Eigen::Matrix3d inertia_of_triangle(
    const EPoint& vertex1,  //!< first vertex of triangle expressed in inertia frame R1
    const EPoint& vertex2,  //!< second vertex of triangle
    const EPoint& vertex3   //!< third vertex of triangle
);

/**  Compute the inertia matrix for a planar facet versus an inertia frame, divided by
 * total area assume that first 2 axis of inertia frame are parallel to the facet, and that 3rd axis
 * is orthogonal to the facet
 */
Eigen::Matrix3d inertia_of_polygon(
    const Matrix3x& verticesInR1  //!< polygon with vertices expressed in inertia frame R1
);

/**
 *  Computes average relative immersion of three points
 *  Needs the indices of those points & a vector of relative heights.
 *  Returns: Average relative immersion
 */
double average_immersion(
    const std::vector<size_t>& idx,     //!< Indices of the points
    const std::vector<double>& delta_z  //!< Vector of relative wave heights (in metres) of all
                                        //!< nodes (positive if point is immerged)
);

/** Compute normal to free surface, oriented downward, knowing the facet vertex, immersion
 * of each vertex and down direction (all in mesh frame) If ever the facet is vertical, this
 * function doesn't have access to normal of free surface, but down_direction can be used instead
 *  See Hydrostatic Force on a plane Surface p. 61-64, Ref ???
 */
EPoint normal_to_free_surface(
    const FacetIterator& that_facet,           //!< the facet of interest
    const EPoint& down_direction,              //!< local down direction expressed in mesh frame
    const Matrix3x& all_nodes,                 //!< the nodes of the mesh
    const std::vector<double>& all_immersions  //!< the immersions for all nodes of the mesh
);

/** Compute a trihedron R2 of the facet convenient for computation of hydrostatic
 * application point:
 * - first axis i2 is parallel to the facet and to the free surface
 * - second axis j2 is parallel to the facet and oriented downward
 * - third axis k2 is normal to the facet
 *  Returns: the coordinate transform matrix of R2 w.r.t. the mesh frame R0 (I.O.W. from R0 to R2),
 * or a null matrix if facet is parallel to free surface
 *  See Hydrostatic Force on a plane Surface p. 61-64, Ref ???
 */
Eigen::Matrix3d facet_trihedron(
    const EPoint& n,  //!< the normal to the facet
    const EPoint& ns  //!< the normal to free surface, oriented downward (in mesh frame)
);

/**  Compute the application point of hydrostatic force for a triangular facet, slowly but
 * exactly
 * \ details
 *  Returns: application point coordinates expressed in same frame as barycentre
 *  See Hydrostatic Force on a plane Surface p. 61-64, Ref ???
 */
EPoint exact_application_point(
    const FacetIterator& that_facet,  //!< the facet of interest
    const EPoint& down_direction,     //!< local down direction expressed in mesh frame
    const double zG,                  //!< Relative immersion of facet barycentre (in metres)
    const Matrix3x& all_nodes,        //!< the nodes of the mesh
    const std::vector<double>& all_immersions  //!< the immersions for all nodes of the mesh
);

/**  Compute the projection of a facet on free surface knowing vertical direction and
 * immersions of each vertex
 */
Matrix3x project_facet_on_free_surface(
    const FacetIterator& that_facet,           //!< the facet of interest
    const EPoint& down_direction,              //!< local down direction expressed in mesh frame
    const Matrix3x& all_nodes,                 //!< the nodes of the mesh
    const std::vector<double>& all_immersions  //!< the immersions for all nodes of the mesh
);

/**  Compute the inertia matrix of the facet w.r.t. provided inertia frame R2;
 *  the inertia frame is specified thru a coordinate transform matrix versus mesh frame R0 (from
 * mesh frame R0 to inertia frame R2); assume that first 2 axis of inertia frame are parallel to the
 * facet, and that 3rd axis is orthogonal to the facet
 */
Eigen::Matrix3d get_inertia_of_polygon_wrt(
    const FacetIterator& that_facet,  //!< the facet of interest
    const Eigen::Matrix3d R20,        //!< coordinates of inertia frame vectors versus mesh frame
    const Matrix3x& all_nodes         //!< the nodes of the mesh
);
