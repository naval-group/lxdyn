#pragma once

#include <iosfwd>
#include <string>
#include <unordered_map>

#include <boost/any.hpp>

namespace ssc {
namespace data_source {
using SignalName = std::string;
using TypeName = std::string;

class TypedSignalName {
public:
    TypedSignalName();
    TypedSignalName(const SignalName& signal_name, const TypeName& type_name);
    bool operator<(const TypedSignalName& rhs) const;
    bool operator==(const TypedSignalName& rhs) const;
    bool operator!=(const TypedSignalName& rhs) const;
    SignalName get_signal_name() const;
    TypeName get_type_name() const;

private:
    SignalName _signal_name;
    TypeName _type_name;
};
}  // namespace data_source
}  // namespace ssc

namespace std {
template <>
struct hash<ssc::data_source::TypedSignalName> {
    std::size_t operator()(const ssc::data_source::TypedSignalName& c) const
    {
        return std::hash<std::string>()(c.get_signal_name() + c.get_type_name());
    }
};
}  // namespace std

namespace ssc {
namespace data_source {
::std::ostream& operator<<(::std::ostream& os, const TypedSignalName& s);

using TypedModuleName = TypedSignalName;

class OwnHash {
public:
    std::size_t operator()(const TypedSignalName& c) const
    {
        return std::hash<std::string>()(c.get_signal_name() + c.get_type_name());
    }
};

using Signals = std::unordered_map<TypedSignalName, boost::any, OwnHash>;
using ConstSignalIterator = Signals::const_iterator;
}  // namespace data_source
}  // namespace ssc
