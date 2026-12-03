#pragma once

#include <algorithm>
#include <cmath>

#include <gz/math/Pose3.hh>
#include <gz/math/Vector3.hh>

// Thumbstick locomotion. The left stick moves the VR rig relative to where the
// head is looking, the right stick turns it in place. The rig is the Gazebo
// world anchor that places the tracking space into the world, so moving it
// carries the eyes, controllers and any grabbed object along with it.
namespace vr::core::Locomotion
{

struct Config
{
    double speed = 2.0;                  // m/s at full deflection
    double turnRate = 1.5707963267948966; // rad/s at full deflection
    double deadzone = 0.15;
    double maxStep = 0.1;                // s; longer frame gaps are clamped
};

// Rescales so the output starts from 0 at the edge of the deadzone.
inline double Deadzone(double value, double deadzone)
{
    const double magnitude = std::abs(value);
    if (magnitude <= deadzone)
        return 0.0;
    const double scaled = (magnitude - deadzone) / (1.0 - deadzone);
    return std::copysign(std::min(scaled, 1.0), value);
}

// Returns the moved anchor. `headPosition` and `headYaw` are the head's
// current world position and heading, `move` is the left stick (x right,
// y forward) and `turn` the right stick x.
inline gz::math::Pose3d Step(const gz::math::Pose3d &anchor,
                             const gz::math::Vector3d &headPosition,
                             double headYaw, double moveX, double moveY,
                             double turnX, double dt, const Config &config = {})
{
    dt = std::clamp(dt, 0.0, config.maxStep);
    const double x = Deadzone(moveX, config.deadzone);
    const double y = Deadzone(moveY, config.deadzone);
    const double turn = Deadzone(turnX, config.deadzone);

    const gz::math::Vector3d forward(std::cos(headYaw), std::sin(headYaw), 0.0);
    const gz::math::Vector3d right(std::sin(headYaw), -std::cos(headYaw), 0.0);
    const gz::math::Vector3d shift =
        (forward * y + right * x) * config.speed * dt;

    // Turning right (positive stick x) rotates the rig clockwise about the
    // head so the user does not swing around the anchor.
    const double yaw = -turn * config.turnRate * dt;
    const gz::math::Pose3d aboutHead =
        gz::math::Pose3d(headPosition, gz::math::Quaterniond::Identity) *
        gz::math::Pose3d(0, 0, 0, 0, 0, yaw) *
        gz::math::Pose3d(-headPosition, gz::math::Quaterniond::Identity);

    gz::math::Pose3d moved = aboutHead * anchor;
    moved.Pos() += shift;
    return moved;
}

}
