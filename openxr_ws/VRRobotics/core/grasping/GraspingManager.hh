#pragma once

#include <array>

#include "core/events/EventBus.hh"
#include "core/grasping/GrabLogic.hh"
#include "core/grasping/ObjectGrab.hh"
#include "core/tracking/ControllerMapper.hh"
#include "core/types/EntityId.hh"
#include "interfaces/ISimulatorDriver.hh"

namespace vr::core
{
// Grasping policy: only the selected object can be grabbed, by one hand at a
// time, on a fresh grip press. While held, the wanted pose (hand pose times
// the offset taken at grab time) goes to the simulator every frame. A release
// with the controller tracked is sent explicitly (the server then throws with
// the hand speed); a lost controller sends nothing and the server lets go
// with zero velocity once the hold messages stop.
class GraspingManager
{
public:
    explicit GraspingManager(EventBus &events) : events_(events) {}

    void SetEnabled(bool enabled) { enabled_ = enabled; }

    // Returns the model held by each hand after this frame.
    std::array<EntityId, 2> Update(
        ISimulatorDriver &simulator,
        const std::array<ControllerMapper::HandWorld, 2> &hands,
        const EntityId &selected);

    bool Holding(unsigned int hand) const { return objectGrab_.Holding(hand); }
    bool HoldingAny() const { return Holding(0) || Holding(1); }
    // True once a holding hand has moved away from where it grabbed.
    bool Moved(const std::array<ControllerMapper::HandWorld, 2> &hands) const;
    void Reset();

private:
    EventBus &events_;
    std::array<GrabLogic, 2> grab_;
    ObjectGrab objectGrab_;
    bool enabled_ = true;
};
}
