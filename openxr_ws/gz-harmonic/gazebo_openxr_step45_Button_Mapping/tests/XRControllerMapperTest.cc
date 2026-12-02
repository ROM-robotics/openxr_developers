#include <cmath>
#include <iostream>
#include <optional>

#include "XRControllerMapper.hh"

#define REQUIRE(condition)                                                    \
    do                                                                        \
    {                                                                         \
        if (!(condition))                                                     \
        {                                                                     \
            std::cerr << "Failed at line " << __LINE__ << ": " #condition     \
                      << '\n';                                                \
            return 1;                                                         \
        }                                                                     \
    } while (false)

namespace
{
bool Near(const gz::math::Vector3d &a, const gz::math::Vector3d &b)
{
    return (a - b).Length() < 1e-6;
}

XrPosef XrPose(float x, float y, float z, float qx, float qy, float qz,
               float qw)
{
    XrPosef pose{};
    pose.position = {x, y, z};
    pose.orientation = {qx, qy, qz, qw};
    return pose;
}
}

int main()
{
    const gz::math::Pose3d anchor(0, 0, 2.0, 0, 0, 0);

    // Neutral at the origin: OpenXR (x, y, z) -> Gazebo (-z, -x, y) + anchor.
    {
        XRInput::HandState hand;
        hand.gripValid = true;
        hand.gripPose = XrPose(0.2f, -0.5f, -0.4f, 0, 0, 0, 1);
        hand.triggerActive = true;
        hand.trigger = 0.75f;
        hand.squeezeActive = true;
        hand.squeeze = 0.8f;
        const auto world = XRControllerMapper::Map(anchor, hand);
        REQUIRE(world.gripVisible);
        REQUIRE(std::abs(world.squeeze - 0.8f) < 1e-6f);
        REQUIRE(!world.aimVisible);
        REQUIRE(Near(world.grip.Pos(), {0.4, -0.2, 1.5}));
        REQUIRE(std::abs(world.trigger - 0.75f) < 1e-6f);
    }

    // A controller at the neutral head position lands on the world anchor,
    // and one 1 m in front of a yawed head lands 1 m ahead of the anchor.
    {
        const XrPosef head = XrPose(0.1f, 0.2f, 0.3f, 0, 0.70710678f, 0,
                                    0.70710678f);
        const auto neutral = XRPoseConverter::Convert(head);
        const gz::math::Pose3d trackingToWorld = anchor * neutral.Inverse();

        XRInput::HandState hand;
        hand.gripValid = hand.aimValid = true;
        hand.gripPose = head;
        hand.aimPose = XrPose(0.1f - 1.0f, 0.2f, 0.3f, 0, 0.70710678f, 0,
                              0.70710678f);
        const auto world = XRControllerMapper::Map(trackingToWorld, hand);
        REQUIRE(Near(world.grip.Pos(), anchor.Pos()));
        REQUIRE(Near(world.aim.Pos(), {1.0, 0.0, 2.0}));
        REQUIRE(world.aim.Rot().Equal(gz::math::Quaterniond::Identity, 1e-4));
    }

    // Lost tracking or a missing alignment hides the controller.
    {
        XRInput::HandState hand;
        hand.triggerActive = true;
        hand.trigger = 1.0f;
        const auto lost = XRControllerMapper::Map(anchor, hand);
        REQUIRE(!lost.gripVisible && !lost.aimVisible);

        hand.gripValid = hand.aimValid = true;
        const auto unaligned = XRControllerMapper::Map(std::nullopt, hand);
        REQUIRE(!unaligned.gripVisible && !unaligned.aimVisible);
        REQUIRE(unaligned.trigger == 0.0f);

        hand.triggerActive = false;
        REQUIRE(XRControllerMapper::Map(anchor, hand).trigger == 0.0f);
    }

    std::cout << "XRControllerMapper tests passed\n";
    return 0;
}
