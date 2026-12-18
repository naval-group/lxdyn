#pragma once

#include <map>
#include <typeinfo>
#include <vector>

#include "ssc/data_source/TypedSignalName.hpp"
#include "ssc/exception_handling/Exception.hpp"

namespace ssc {
namespace data_source {
class SignalContainerException : public ::ssc::exception_handling::Exception {
public:
    using Exception::Exception;
};

class SignalContainer {
public:
    Signals get_all_signals() const;

    std::vector<TypedSignalName> get_closest_match(const TypedSignalName& name) const
    {
        std::vector<TypedSignalName> ret;
        ConstSignalIterator it = signals_.begin();
        for (; it != signals_.end(); ++it) {
            const TypedSignalName& s = it->first;
            if ((s.get_signal_name() == name.get_signal_name()) or
                (s.get_type_name() == name.get_type_name())) {
                ret.push_back(s);
            }
        }
        return ret;
    }

    template <typename T>
    void set(const std::string& signal_name, const T& value)
    {
        const TypedSignalName map_name(signal_name, typeid(T).name());
        signals_[map_name] = value;
    }

    template <typename T>
    T get(const std::string& signal_name) const
    {
        const TypedSignalName name(signal_name, typeid(T).name());
        ConstSignalIterator it = signals_.find(name);
        if (it == signals_.end()) {
            std::string msg = "unable to find a signal named '";
            msg += name.get_signal_name();
            msg += "' of type '" + name.get_type_name() + "'";
            const std::string function_name =
                std::string(typeid(T).name()) + " " + __PRETTY_FUNCTION__;
            THROW(function_name, SignalContainerException, msg);
        }
        return boost::any_cast<T>(it->second);
    }

    bool has(const TypedSignalName& signal_name) const
    {
        return signals_.find(signal_name) != signals_.end();
    }

    template <class T>
    typename std::map<SignalName, T> get_all() const
    {
        std::map<SignalName, T> ret;
        for (ConstSignalIterator it = signals_.begin(); it != signals_.end(); ++it) {
            if (it->first.get_type_name() == typeid(T).name()) {
                ret.insert(
                    std::make_pair(it->first.get_signal_name(), boost::any_cast<T>(it->second)));
            }
        }
        return ret;
    }

    /**
     *  Removes all signals from container
     */
    void clear();

    template <class T>
    void remove(const std::string& name)
    {
        const TypedSignalName tname(name, typeid(T).name());
        signals_.erase(tname);
    }

    size_t size() const;

    /**
     *  Returns: All the signals currently in the SignalContainer
     */
    std::vector<std::string> get_all_signal_names() const;

private:
    Signals signals_;
};
}  // namespace data_source
}  // namespace ssc
