#include "core/controller/ControllerManager.hh"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <string>

namespace vr::core
{
namespace
{
std::string Upper(std::string text)
{
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return std::toupper(c); });
    return text;
}
}

ControllerManager::ControllerManager(EventBus &events) : events_(events)
{
    SetBindings(BindingSet::Default());
}

void ControllerManager::SetBindings(const BindingSet &bindings)
{
    bindings_ = bindings;
    modes_.Configure(bindings_.Modes(), bindings_.defaultMode);
    Activate();
}

void ControllerManager::Activate()
{
    active_ = bindings_.Resolve(modes_.Current());
}

bool ControllerManager::SetMode(InteractionMode mode)
{
    const auto before = modes_.Current();
    if (!modes_.Set(mode))
        return false;
    if (before != mode)
    {
        Activate();
        std::cout << "[XRMode] " << Name(before) << " -> " << Name(mode)
                  << std::endl;
        events_.Publish({CoreEvent::Type::ModeChanged, kRightHand, {},
                         Upper(Name(mode))});
    }
    return true;
}

bool ControllerManager::CycleMode()
{
    const auto before = modes_.Current();
    if (!modes_.CycleNext())
        return false;
    Activate();
    std::cout << "[XRMode] " << Name(before) << " -> "
              << Name(modes_.Current()) << std::endl;
    events_.Publish({CoreEvent::Type::ModeChanged, kRightHand, {},
                     Upper(Name(modes_.Current()))});
    return true;
}

std::vector<ControllerManager::Press> ControllerManager::Update(
    const InputFrame &input)
{
    value_ = input.value;
    stick_ = input.stick;

    std::array<bool, kLogicalInputCount> pressedNow{};
    for (int i = 0; i < kLogicalInputCount; ++i)
    {
        if (IsAxis(static_cast<LogicalInput>(i)))
            continue;
        if (!down_[i] && value_[i] >= kPress)
        {
            down_[i] = true;
            pressedNow[i] = true;
        }
        else if (down_[i] && value_[i] <= kRelease)
        {
            down_[i] = false;
        }
    }

    std::vector<Press> presses;
    for (const auto &binding : active_)
    {
        if (IsAxisAction(binding.action))
            continue;
        if (pressedNow[static_cast<int>(binding.input)])
            presses.push_back({binding.action, HandOf(binding.input)});
    }
    return presses;
}

float ControllerManager::Value(Action action) const
{
    return std::max(HandValue(action, kLeftHand), HandValue(action, kRightHand));
}

float ControllerManager::HandValue(Action action, unsigned int hand) const
{
    float value = 0.0f;
    for (const auto &binding : active_)
    {
        if (binding.action == action && !IsAxis(binding.input) &&
            HandOf(binding.input) == hand)
            value = std::max(value, value_[static_cast<int>(binding.input)]);
    }
    return value;
}

Axis2 ControllerManager::AxisValue(Action action) const
{
    for (const auto &binding : active_)
    {
        if (binding.action == action && IsAxis(binding.input))
            return stick_[binding.input == LogicalInput::StickRight ? 1 : 0];
    }
    return {};
}

void ControllerManager::ClearInputs()
{
    value_ = {};
    stick_ = {};
}

void ControllerManager::LogBindings() const
{
    std::cout << "[XRControls] mode " << Name(modes_.Current())
              << " (available:";
    for (const auto mode : modes_.Available())
        std::cout << ' ' << Name(mode);
    std::cout << ")" << std::endl;
    for (const auto &binding : active_)
        std::cout << "[XRControls] " << Name(binding.action) << " = "
                  << Name(binding.input) << std::endl;
}
}
