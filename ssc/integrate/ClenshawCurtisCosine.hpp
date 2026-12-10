#pragma once

#include "ssc/integrate/ClenshawCurtis.hpp"

namespace ssc {
namespace integrate {
class ClenshawCurtisCosine : public ClenshawCurtis {
public:
    explicit ClenshawCurtisCosine(const double tau);
    ClenshawCurtisCosine(const Function& f, const double tau);

private:
    ClenshawCurtisCosine();
    int get_internal_type_number() const override;
};
}  // namespace integrate
}  // namespace ssc
