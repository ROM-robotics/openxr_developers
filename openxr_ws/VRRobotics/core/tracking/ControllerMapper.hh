#pragma once

#include <array>
#include <optional>

#include <gz/math/Pose3.hh>

#include "core/types/InputFrame.hh"

// Maps controller poses from tracking space into the Gazebo world with the
// same transform the eye cameras use, so headset, controllers and world
// objects stay aligned.
namespace vr::core::ControllerMapper
{
struct HandWorld
{
    bool gripVisible = false;
    bool aimVisible = false;
    gz::math::Pose3d grip;
    gz::math::Pose3d aim;
    float trigger = 0.0f;   // Select value of this hand
    float squeeze = 0.0f;   // Grab value of this hand
};

// Poses that are not valid, or that cannot be aligned yet, stay hidden.
inline HandWorld Map(const std::optional<gz::math::Pose3d> &trackingToWorld,
                     const HandPose &hand, float trigger, float squeeze)
{
    HandWorld out;
    if (!trackingToWorld)
        return out;
    if (hand.gripValid)
    {
        out.gripVisible = true;
        out.grip = *trackingToWorld * hand.grip;
    }
    if (hand.aimValid)
    {
        out.aimVisible = true;
        out.aim = *trackingToWorld * hand.aim;
    }
    out.trigger = trigger;
    out.squeeze = squeeze;
    return out;
}
}
