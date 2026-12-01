#pragma once

#include <array>
#include <optional>

#include <gz/math/Pose3.hh>
#include <openxr/openxr.h>

#include "XRInput.hh"
#include "XRPoseConverter.hh"

// Maps controller poses from the OpenXR local space into the Gazebo world.
// The transform is the same one the eye cameras use
// (worldAnchor * neutralTracking^-1), so headset, controllers and world
// objects stay aligned after a recenter.
namespace XRControllerMapper
{

struct HandWorld
{
    bool gripVisible = false;
    bool aimVisible = false;
    gz::math::Pose3d grip;
    gz::math::Pose3d aim;
    float trigger = 0.0f;
    float squeeze = 0.0f;
};

inline gz::math::Pose3d ToWorld(const gz::math::Pose3d &trackingToWorld,
                                const XrPosef &pose)
{
    return trackingToWorld * XRPoseConverter::Convert(pose);
}

// Poses that are not valid, or that cannot be aligned yet, stay hidden.
inline HandWorld Map(const std::optional<gz::math::Pose3d> &trackingToWorld,
                     const XRInput::HandState &hand)
{
    HandWorld out;
    if (!trackingToWorld)
        return out;
    if (hand.gripValid)
    {
        out.gripVisible = true;
        out.grip = ToWorld(*trackingToWorld, hand.gripPose);
    }
    if (hand.aimValid)
    {
        out.aimVisible = true;
        out.aim = ToWorld(*trackingToWorld, hand.aimPose);
    }
    out.trigger = hand.triggerActive ? hand.trigger : 0.0f;
    out.squeeze = hand.squeezeActive ? hand.squeeze : 0.0f;
    return out;
}

inline std::array<HandWorld, 2>
MapBoth(const std::optional<gz::math::Pose3d> &trackingToWorld,
        const XRInput::HandState &left, const XRInput::HandState &right)
{
    return {Map(trackingToWorld, left), Map(trackingToWorld, right)};
}

}
