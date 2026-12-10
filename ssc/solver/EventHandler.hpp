#pragma once

namespace ssc {
namespace solver {
class EventHandler {
public:
    virtual ~EventHandler() = default;
    virtual bool detected_state_events() const
    {
        return false;
    }

    virtual void locate_event() {}

    virtual void run_event_actions() {}
};
}  // namespace solver
}  // namespace ssc
