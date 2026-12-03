#pragma once

#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "core/types/EntityId.hh"

namespace vr::core
{
// Discrete things that happened in the core during a frame.
struct CoreEvent
{
    enum class Type
    {
        HoverBegan,        // entity = hovered model
        SelectionChanged,  // entity = new selection (empty = cleared)
        GrabBegan,         // entity = held model
        GrabEnded,         // entity = released model; tracked = false on loss
        ActionPressed,     // a discrete action ran; text = action name
        ModeChanged,       // text = new interaction mode name
        StateChanged,      // text = "Old -> New" interaction state
    };

    Type type;
    unsigned int hand = 0;
    EntityId entity;
    std::string text;
    bool tracked = true;
};

// Synchronous observer list. Like every core class it is used from the render
// thread only, so it has no lock.
class EventBus
{
public:
    using Handler = std::function<void(const CoreEvent &)>;

    void Subscribe(Handler handler) { handlers_.push_back(std::move(handler)); }
    void Publish(const CoreEvent &event) const
    {
        for (const auto &handler : handlers_)
            handler(event);
    }

private:
    std::vector<Handler> handlers_;
};
}
