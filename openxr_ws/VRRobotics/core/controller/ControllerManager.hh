#pragma once

#include <array>
#include <vector>

#include "core/controller/Bindings.hh"
#include "core/controller/InteractionMode.hh"
#include "core/events/EventBus.hh"
#include "core/types/InputFrame.hh"

namespace vr::core
{
// Turns the logical inputs of a frame into actions, using the bindings of the
// active interaction mode. Replaces step 46 XRControls.
class ControllerManager
{
public:
    // A discrete action whose button went down this frame.
    struct Press
    {
        Action action;
        unsigned int hand;
    };

    explicit ControllerManager(EventBus &events);

    // Hot reload: no XR session restart is needed because the OpenXR actions
    // are raw physical inputs. The current mode is kept when it still exists.
    void SetBindings(const BindingSet &bindings);
    const BindingSet &Bindings() const { return bindings_; }
    const std::vector<Binding> &Active() const { return active_; }

    InteractionMode Mode() const { return modes_.Current(); }
    bool SetMode(InteractionMode mode);
    bool CycleMode();

    // Call once per frame. Returns the discrete actions that were pressed.
    std::vector<Press> Update(const InputFrame &input);

    // Strongest value (0..1) over every input bound to the action.
    float Value(Action action) const;
    // The same, counting only inputs on one hand (0 = left, 1 = right).
    float HandValue(Action action, unsigned int hand) const;
    // Stick bound to an axis action (zero when unbound).
    Axis2 AxisValue(Action action) const;

    // Forgets held buttons (e.g. when tracking is lost).
    void ClearInputs();
    void LogBindings() const;

private:
    static constexpr float kPress = 0.6f;
    static constexpr float kRelease = 0.3f;

    void Activate();

    EventBus &events_;
    BindingSet bindings_;
    InteractionModeMachine modes_;
    std::vector<Binding> active_;
    std::array<float, kLogicalInputCount> value_{};
    std::array<bool, kLogicalInputCount> down_{};
    std::array<Axis2, 2> stick_{};
};
}
