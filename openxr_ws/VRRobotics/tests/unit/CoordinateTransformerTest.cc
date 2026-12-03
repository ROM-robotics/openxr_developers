#include <cmath>
#include <iostream>
#include <optional>

#include "core/tracking/ControllerMapper.hh"
#include "core/tracking/CoordinateTransformer.hh"
#include "core/tracking/TrackingOrigin.hh"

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

using namespace vr::core;

namespace
{
bool Near(const gz::math::Vector3d &a, const gz::math::Vector3d &b)
{
    return (a - b).Length() < 1e-6;
}

// OpenXR pose (position, quaternion xyzw) in Gazebo FLU axes.
gz::math::Pose3d XrPose(double x, double y, double z, double qx, double qy,
                        double qz, double qw)
{
    return CoordinateTransformer::PoseFromOpenXR(x, y, z, qw, qx, qy, qz);
}
}

int main()
{
    const gz::math::Pose3d anchor(0, 0, 2.0, 0, 0, 0);

    // Neutral at the origin: OpenXR (x, y, z) -> Gazebo (-z, -x, y) + anchor.
    {
        HandPose hand;
        hand.gripValid = true;
        hand.grip = XrPose(0.2, -0.5, -0.4, 0, 0, 0, 1);
        const auto world = ControllerMapper::Map(anchor, hand, 0.75f, 0.8f);
        REQUIRE(world.gripVisible);
        REQUIRE(std::abs(world.squeeze - 0.8f) < 1e-6f);
        REQUIRE(!world.aimVisible);
        REQUIRE(Near(world.grip.Pos(), {0.4, -0.2, 1.5}));
        REQUIRE(std::abs(world.trigger - 0.75f) < 1e-6f);
    }

    // A controller at the neutral head position lands on the world anchor,
    // and one 1 m in front of a yawed head lands 1 m ahead of the anchor.
    {
        const auto head = XrPose(0.1, 0.2, 0.3, 0, 0.70710678, 0, 0.70710678);
        const gz::math::Pose3d trackingToWorld =
            CoordinateTransformer::TrackingToWorld(anchor, head);

        HandPose hand;
        hand.gripValid = hand.aimValid = true;
        hand.grip = head;
        hand.aim = XrPose(0.1 - 1.0, 0.2, 0.3, 0, 0.70710678, 0, 0.70710678);
        const auto world = ControllerMapper::Map(trackingToWorld, hand, 0, 0);
        REQUIRE(Near(world.grip.Pos(), anchor.Pos()));
        REQUIRE(Near(world.aim.Pos(), {1.0, 0.0, 2.0}));
        REQUIRE(world.aim.Rot().Equal(gz::math::Quaterniond::Identity, 1e-4));
    }

    // Lost tracking or a missing alignment hides the controller.
    {
        HandPose hand;
        const auto lost = ControllerMapper::Map(anchor, hand, 1.0f, 0.0f);
        REQUIRE(!lost.gripVisible && !lost.aimVisible);

        hand.gripValid = hand.aimValid = true;
        const auto unaligned = ControllerMapper::Map(std::nullopt, hand, 1, 1);
        REQUIRE(!unaligned.gripVisible && !unaligned.aimVisible);
        REQUIRE(unaligned.trigger == 0.0f);
    }

    // A recenter taken while the head is rolled upside down keeps the world
    // upright: only yaw enters the tracking alignment.
    {
        TrackingOrigin origin;
        WorldAnchor worldAnchor;
        REQUIRE(!origin.TrackingToWorld(worldAnchor));
        const auto level = XrPose(0, 0, 0, 0, 0, 0, 1);
        origin.Update(level, level);
        REQUIRE(origin.TrackingToWorld(worldAnchor));
        const auto rolled = XrPose(0, 0, 0, 0, 0, 1, 0);
        origin.Update(rolled, rolled);  // no recenter requested: unchanged
        REQUIRE(origin.Neutral()->Rot().Equal(gz::math::Quaterniond::Identity,
                                              1e-9));
        origin.RequestRecenter();
        origin.Update(rolled, rolled);
        const auto toWorld = origin.TrackingToWorld(worldAnchor);
        REQUIRE(toWorld);
        REQUIRE((toWorld->Rot().RotateVector(gz::math::Vector3d::UnitZ) -
                 gz::math::Vector3d::UnitZ).Length() < 1e-6);
        REQUIRE(!origin.RecenterPending());
    }

    std::cout << "CoordinateTransformer tests passed\n";
    return 0;
}
