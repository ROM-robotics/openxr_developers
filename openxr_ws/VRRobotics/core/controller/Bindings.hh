#pragma once

#include <map>
#include <string>
#include <vector>

#include "core/types/InputFrame.hh"

namespace vr::core
{
// What the user wants to do, independent of the button that asks for it.
enum class Action
{
    Select,          // held: pick the object under the aim ray
    Grab,            // held: hold the selected object
    Sprint,          // held: walk faster
    Pause,           // pressed: toggle simulation pause / play
    Recenter,        // pressed: face forward from the current head pose
    ResetWorld,      // pressed: put every model back to its starting pose
    CycleDashboard,  // pressed: wrist -> head-locked -> off
    CycleMode,       // pressed: next interaction mode
    Walk,            // axis: move relative to the head direction
    Turn,            // axis (x): turn in place
    Count
};
constexpr int kActionCount = static_cast<int>(Action::Count);

// Interaction modes change which bindings apply, so a few buttons can do
// more. Only the modes listed in the bindings file are reachable.
enum class InteractionMode
{
    Navigate,
    Select,
    Grab,
    Teleport,
    Menu,
    Count
};

const char *Name(Action action);
bool ParseAction(const std::string &name, Action &action);
bool IsAxisAction(Action action);
// Axis actions need a stick; every other action needs a button or trigger.
bool Compatible(Action action, LogicalInput input);

const char *Name(InteractionMode mode);
bool ParseMode(const std::string &name, InteractionMode &mode);

struct Binding
{
    LogicalInput input;
    Action action;
    bool operator==(const Binding &other) const
    {
        return input == other.input && action == other.action;
    }
};

// Second stage of the controller mapping: logical input -> action. The first
// stage (physical path -> logical input) is the device profile, read by the
// XR driver. `global` applies in every mode; a mode binding for the same input
// replaces the global one while that mode is active.
struct BindingSet
{
    InteractionMode defaultMode = InteractionMode::Navigate;
    std::vector<Binding> global;
    std::map<InteractionMode, std::vector<Binding>> modes;

    // Same as profiles/bindings/default.yaml (and the step 46 controls.conf).
    static BindingSet Default();

    std::vector<Binding> Resolve(InteractionMode mode) const;
    // Modes that have a section, in enum order; always holds defaultMode.
    std::vector<InteractionMode> Modes() const;
};
}
