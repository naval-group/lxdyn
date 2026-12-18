#include "ssc/data_source/SignalContainer.hpp"

using namespace ssc::data_source;

Signals SignalContainer::get_all_signals() const
{
    return signals_;
}

void SignalContainer::clear()
{
    signals_.clear();
}

std::vector<std::string> SignalContainer::get_all_signal_names() const
{
    std::vector<std::string> ret;
    for (ConstSignalIterator it = signals_.begin(); it != signals_.end(); ++it) {
        ret.push_back(it->first.get_signal_name());
    }
    return ret;
}

/**
 *  Get the number of signals.
 *  Returns: Number of signals in container.
 */
size_t SignalContainer::size() const
{
    return signals_.size();
}
