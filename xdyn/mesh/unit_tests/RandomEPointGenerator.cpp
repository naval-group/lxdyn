#include "ssc/random_data_generator.hpp"

#include "xdyn/mesh/GeometricTypes3d.hpp"

namespace ssc {
namespace random_data_generator {
template <>
EPoint TypedScalarDataGenerator<EPoint>::get() const
{
    return EPoint(random<double>(), random<double>(), random<double>());
}
}  // namespace random_data_generator
}  // namespace ssc
