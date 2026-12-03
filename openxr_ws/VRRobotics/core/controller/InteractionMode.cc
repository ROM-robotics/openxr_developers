#include "core/controller/InteractionMode.hh"

#include <algorithm>

namespace vr::core
{
void InteractionModeMachine::Configure(
    const std::vector<InteractionMode> &available, InteractionMode initial)
{
    available_ = available.empty()
        ? std::vector<InteractionMode>{initial} : available;
    // Keep the current mode across a bindings reload when it still exists.
    if (!configured_ || std::find(available_.begin(), available_.end(),
                                  current_) == available_.end())
        current_ = initial;
    configured_ = true;
    if (std::find(available_.begin(), available_.end(), current_) ==
        available_.end())
        current_ = available_.front();
}

bool InteractionModeMachine::Set(InteractionMode mode)
{
    if (std::find(available_.begin(), available_.end(), mode) ==
        available_.end())
        return false;
    current_ = mode;
    return true;
}

bool InteractionModeMachine::CycleNext()
{
    if (available_.size() < 2)
        return false;
    auto it = std::find(available_.begin(), available_.end(), current_);
    current_ = (it == available_.end() || ++it == available_.end())
        ? available_.front() : *it;
    return true;
}
}
