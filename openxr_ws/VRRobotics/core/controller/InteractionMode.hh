#pragma once

#include <vector>

#include "core/controller/Bindings.hh"

namespace vr::core
{
// Which interaction mode is active. Only modes that the bindings define are
// reachable; cycling walks through them in a fixed order.
class InteractionModeMachine
{
public:
    void Configure(const std::vector<InteractionMode> &available,
                   InteractionMode initial);

    InteractionMode Current() const { return current_; }
    const std::vector<InteractionMode> &Available() const { return available_; }

    // False (and no change) for a mode that is not available.
    bool Set(InteractionMode mode);
    // Returns true when the mode changed.
    bool CycleNext();

private:
    std::vector<InteractionMode> available_{InteractionMode::Navigate};
    InteractionMode current_ = InteractionMode::Navigate;
    bool configured_ = false;
};
}
