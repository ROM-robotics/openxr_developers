#include "core/haptics/HapticManager.hh"

#include <utility>

namespace vr::core
{
HapticManager::HapticManager(EventBus &events)
{
    events.Subscribe([this](const CoreEvent &event) { OnEvent(event); });
}

void HapticManager::OnEvent(const CoreEvent &event)
{
    switch (event.type)
    {
        case CoreEvent::Type::HoverBegan:
            Add(event.hand, policy_.hover);
            break;
        case CoreEvent::Type::SelectionChanged:
            Add(event.hand, event.entity.empty() ? policy_.deselect
                                                 : policy_.select);
            break;
        case CoreEvent::Type::GrabBegan:
            Add(event.hand, policy_.grab);
            break;
        case CoreEvent::Type::GrabEnded:
            Add(event.hand, policy_.release);
            break;
        case CoreEvent::Type::ActionPressed:
        case CoreEvent::Type::ModeChanged:
            Add(event.hand, policy_.button);
            break;
        default:
            break;
    }
}

void HapticManager::Add(unsigned int hand, const Cue &cue)
{
    if (enabled_ && hand <= 1)
        pending_.push_back({hand, cue.amplitude, cue.seconds});
}

std::vector<HapticRequest> HapticManager::Take()
{
    std::vector<HapticRequest> out;
    out.swap(pending_);
    return out;
}
}
