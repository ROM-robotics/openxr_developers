#include "core/types/InputFrame.hh"

namespace vr::core
{
namespace
{
constexpr const char *kNames[kLogicalInputCount] = {
    "trigger_left", "trigger_right", "grip_left", "grip_right",
    "primary_left", "primary_right", "secondary_left", "secondary_right",
    "stick_click_left", "stick_click_right", "stick_left", "stick_right"};
}

const char *Name(LogicalInput input)
{
    const int index = static_cast<int>(input);
    return index >= 0 && index < kLogicalInputCount ? kNames[index] : "?";
}

bool ParseLogicalInput(const std::string &name, LogicalInput &input)
{
    for (int i = 0; i < kLogicalInputCount; ++i)
    {
        if (name == kNames[i])
        {
            input = static_cast<LogicalInput>(i);
            return true;
        }
    }
    return false;
}

bool IsAxis(LogicalInput input)
{
    return input == LogicalInput::StickLeft || input == LogicalInput::StickRight;
}

unsigned int HandOf(LogicalInput input)
{
    return static_cast<int>(input) % 2 == 0 ? kLeftHand : kRightHand;
}
}
