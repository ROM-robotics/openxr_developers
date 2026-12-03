#pragma once

#include <array>
#include <string>

#include <gz/math/Pose3.hh>

namespace vr::core
{
constexpr unsigned int kLeftHand = 0;
constexpr unsigned int kRightHand = 1;

// Hardware-independent controller inputs. A device profile maps physical
// paths (e.g. /user/hand/right/input/a/click) to these; bindings map these to
// actions. Hardware changes only touch the device profile.
enum class LogicalInput
{
    TriggerLeft, TriggerRight,
    GripLeft, GripRight,
    PrimaryLeft, PrimaryRight,        // X / A on Meta Touch
    SecondaryLeft, SecondaryRight,    // Y / B on Meta Touch
    StickClickLeft, StickClickRight,
    StickLeft, StickRight,            // 2D axes
    Count
};
constexpr int kLogicalInputCount = static_cast<int>(LogicalInput::Count);

const char *Name(LogicalInput input);
bool ParseLogicalInput(const std::string &name, LogicalInput &input);
bool IsAxis(LogicalInput input);
unsigned int HandOf(LogicalInput input);

struct Axis2
{
    float x = 0.0f;
    float y = 0.0f;
};

// Controller poses in tracking space, already in Gazebo FLU axes
// (see tracking/CoordinateTransformer.hh).
struct HandPose
{
    bool gripValid = false;
    bool aimValid = false;
    gz::math::Pose3d grip;
    gz::math::Pose3d aim;
};

// Everything the XR driver read from the controllers in one frame.
struct InputFrame
{
    std::array<float, kLogicalInputCount> value{};  // buttons/triggers 0..1
    std::array<Axis2, 2> stick{};                   // left, right
    std::array<HandPose, 2> hands{};

    float Value(LogicalInput input) const
    {
        return value[static_cast<int>(input)];
    }
    void Set(LogicalInput input, float v) { value[static_cast<int>(input)] = v; }
    Axis2 Stick(LogicalInput input) const
    {
        return input == LogicalInput::StickRight ? stick[1] : stick[0];
    }
};
}
