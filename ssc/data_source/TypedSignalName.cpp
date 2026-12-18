#include "ssc/data_source/TypedSignalName.hpp"

#include <ostream>

using namespace ssc::data_source;

TypedSignalName::TypedSignalName(const SignalName& signal_name, const TypeName& type_name)
    : _signal_name(signal_name), _type_name(type_name)
{
}

TypedSignalName::TypedSignalName() : _signal_name(""), _type_name("") {}

bool TypedSignalName::operator<(const TypedSignalName& rhs) const
{
    const bool is_lower =
        ((_signal_name < rhs._signal_name) ||
         ((_signal_name == rhs._signal_name) && (_type_name < rhs._type_name)));
    return is_lower;
}

bool TypedSignalName::operator==(const TypedSignalName& rhs) const
{
    return (_signal_name == rhs._signal_name) && (_type_name == rhs._type_name);
}

bool TypedSignalName::operator!=(const TypedSignalName& rhs) const
{
    return not(operator==(rhs));
}

SignalName TypedSignalName::get_signal_name() const
{
    return _signal_name;
}
TypeName TypedSignalName::get_type_name() const
{
    return _type_name;
}

namespace ssc {
namespace data_source {
::std::ostream& operator<<(::std::ostream& os, const TypedSignalName& s)
{
    os << s.get_signal_name() << "(:" << s.get_type_name() << ")";
    return os;
}
}  // namespace data_source
}  // namespace ssc
