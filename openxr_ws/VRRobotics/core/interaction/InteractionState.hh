#pragma once

// The overall interaction state, derived from what is true this frame.
//
//   Idle          nothing is pointed at or selected
//   Hovering      the ray is on a selectable object
//   Selected      an object is selected (not held)
//   Grabbed       an object is held, the hand has not moved it yet
//   Manipulating  an object is held and has been moved
//   Releasing     a grab just ended (short, lets physics take over)
namespace vr::core
{
class InteractionState
{
public:
    enum class State { Idle, Hovering, Selected, Grabbed, Manipulating,
                       Releasing };

    struct Facts
    {
        bool hovering = false;
        bool selected = false;
        bool grabbed = false;
        bool moved = false;
    };

    static constexpr double kReleasingSeconds = 0.15;

    static const char *Name(State state)
    {
        switch (state)
        {
            case State::Idle: return "Idle";
            case State::Hovering: return "Hovering";
            case State::Selected: return "Selected";
            case State::Grabbed: return "Grabbed";
            case State::Manipulating: return "Manipulating";
            case State::Releasing: return "Releasing";
        }
        return "?";
    }

    // Returns true when the state changed.
    bool Update(const Facts &facts, double dt)
    {
        State next;
        if (facts.grabbed)
        {
            wasGrabbed_ = true;
            releasing_ = 0.0;
            next = facts.moved ? State::Manipulating : State::Grabbed;
        }
        else
        {
            if (wasGrabbed_)
            {
                wasGrabbed_ = false;
                releasing_ = kReleasingSeconds;
            }
            releasing_ -= dt;
            if (releasing_ > 0.0)
                next = State::Releasing;
            else if (facts.selected)
                next = State::Selected;
            else if (facts.hovering)
                next = State::Hovering;
            else
                next = State::Idle;
        }
        const bool changed = next != state_;
        state_ = next;
        return changed;
    }

    State Get() const { return state_; }

private:
    State state_ = State::Idle;
    bool wasGrabbed_ = false;
    double releasing_ = 0.0;
};
}
