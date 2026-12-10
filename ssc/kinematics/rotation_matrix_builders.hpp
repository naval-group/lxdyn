#pragma once

#include "ssc/kinematics/RotationMatrix.hpp"

namespace ssc {
namespace kinematics {
class EulerAngles;

/**
 *  36 different rotation matrices
 *  Intrinsic/Extrinsic, axis/angle order convention, Proper Euler/Cardan
 */

using IntrinsicOrExtrinsic = enum { EXTRINSIC, INTRINSIC };
using OrderConvention = enum { CHANGING_ANGLE_ORDER, CHANGING_AXIS_ORDER };
template <IntrinsicOrExtrinsic, OrderConvention, int I, int J, int K>
RotationMatrix rotation_matrix(const EulerAngles& angles);
RotationMatrix
rot(const double lambda1, const double lambda2, const double lambda3, const double beta);

template <IntrinsicOrExtrinsic, OrderConvention, int I, int J, int K>
EulerAngles euler_angles(const RotationMatrix& R);
}  // namespace kinematics
}  // namespace ssc
