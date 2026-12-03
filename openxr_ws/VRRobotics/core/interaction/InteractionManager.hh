#pragma once

#include <array>

#include "core/events/EventBus.hh"
#include "core/interaction/InteractionState.hh"
#include "core/interaction/SelectionLogic.hh"
#include "core/tracking/ControllerMapper.hh"
#include "core/types/EntityId.hh"
#include "interfaces/ISimulatorDriver.hh"

namespace vr::core
{
// Ray pointing and selection. The aim ray of each hand stops at the first
// object; only interactive objects are hovered. A trigger press while
// hovering selects (one selection shared by both hands), a press on empty
// space clears it. The selection cannot change while an object is held.
class InteractionManager
{
public:
    struct HandResult
    {
        EntityId hovered;
        double hitDistance = -1.0;
    };

    static constexpr double kDefaultMaxRayDistance = 10.0;

    explicit InteractionManager(EventBus &events) : events_(events) {}

    void SetEnabled(bool enabled) { enabled_ = enabled; }
    void SetMaxRayDistance(double metres)
    {
        if (metres > 0.0)
            maxRayDistance_ = metres;
    }
    double MaxRayDistance() const { return maxRayDistance_; }

    std::array<HandResult, 2> Update(
        ISimulatorDriver &simulator,
        const std::array<ControllerMapper::HandWorld, 2> &hands,
        bool holding);

    // Derives Idle / Hovering / Selected / Grabbed / ... for this frame.
    void UpdateState(const InteractionState::Facts &facts, double dt);

    const EntityId &Selected() const { return selected_; }
    InteractionState::State State() const { return state_.Get(); }
    void Reset();

private:
    struct Hand
    {
        SelectionLogic logic;
        EntityId lastHover;
    };

    EventBus &events_;
    std::array<Hand, 2> hands_;
    EntityId selected_;
    InteractionState state_;
    double maxRayDistance_ = kDefaultMaxRayDistance;
    bool enabled_ = true;
};
}
