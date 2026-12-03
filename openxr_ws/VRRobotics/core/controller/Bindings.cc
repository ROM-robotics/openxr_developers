#include "core/controller/Bindings.hh"

#include <algorithm>

namespace vr::core
{
namespace
{
constexpr const char *kActionNames[kActionCount] = {
    "select", "grab", "sprint", "pause", "recenter", "reset_world",
    "cycle_dashboard", "cycle_mode", "walk", "turn"};
constexpr const char *kModeNames[static_cast<int>(InteractionMode::Count)] = {
    "navigate", "select", "grab", "teleport", "menu"};
}

const char *Name(Action action)
{
    const int i = static_cast<int>(action);
    return i >= 0 && i < kActionCount ? kActionNames[i] : "?";
}

bool ParseAction(const std::string &name, Action &action)
{
    for (int i = 0; i < kActionCount; ++i)
    {
        if (name == kActionNames[i])
        {
            action = static_cast<Action>(i);
            return true;
        }
    }
    return false;
}

bool IsAxisAction(Action action)
{
    return action == Action::Walk || action == Action::Turn;
}

bool Compatible(Action action, LogicalInput input)
{
    return IsAxisAction(action) == IsAxis(input);
}

const char *Name(InteractionMode mode)
{
    const int i = static_cast<int>(mode);
    return i >= 0 && i < static_cast<int>(InteractionMode::Count) ? kModeNames[i]
                                                                  : "?";
}

bool ParseMode(const std::string &name, InteractionMode &mode)
{
    for (int i = 0; i < static_cast<int>(InteractionMode::Count); ++i)
    {
        if (name == kModeNames[i])
        {
            mode = static_cast<InteractionMode>(i);
            return true;
        }
    }
    return false;
}

BindingSet BindingSet::Default()
{
    using L = LogicalInput;
    BindingSet set;
    set.defaultMode = InteractionMode::Navigate;
    set.global = {
        {L::StickLeft, Action::Walk},
        {L::StickRight, Action::Turn},
        {L::PrimaryRight, Action::Pause},
        {L::SecondaryRight, Action::Recenter},
        {L::PrimaryLeft, Action::CycleDashboard},
        {L::SecondaryLeft, Action::ResetWorld},
    };
    set.modes[InteractionMode::Navigate] = {
        {L::TriggerRight, Action::Select},
        {L::TriggerLeft, Action::Sprint},
        {L::GripLeft, Action::Grab},
        {L::GripRight, Action::Grab},
    };
    return set;
}

std::vector<Binding> BindingSet::Resolve(InteractionMode mode) const
{
    std::vector<Binding> result;
    const auto found = modes.find(mode);
    const std::vector<Binding> none;
    const auto &modeBindings = found == modes.end() ? none : found->second;
    for (const auto &binding : global)
    {
        const bool replaced = std::any_of(
            modeBindings.begin(), modeBindings.end(),
            [&](const Binding &b) { return b.input == binding.input; });
        if (!replaced)
            result.push_back(binding);
    }
    result.insert(result.end(), modeBindings.begin(), modeBindings.end());
    return result;
}

std::vector<InteractionMode> BindingSet::Modes() const
{
    std::vector<InteractionMode> result;
    for (int i = 0; i < static_cast<int>(InteractionMode::Count); ++i)
    {
        const auto mode = static_cast<InteractionMode>(i);
        if (mode == defaultMode || modes.count(mode))
            result.push_back(mode);
    }
    return result;
}
}
