#include "core/locomotion/LocomotionManager.hh"

#include <cmath>
#include <iostream>

namespace vr::core
{
void LocomotionManager::Update(
    WorldAnchor &anchor, const std::optional<gz::math::Pose3d> &trackingToWorld,
    const gz::math::Pose3d &headInTracking, Axis2 walk, float turnX,
    bool sprinting, double nowSeconds)
{
    const double dt = lastUpdate_ < 0.0 ? 0.0 : nowSeconds - lastUpdate_;
    lastUpdate_ = nowSeconds;
    if (!enabled_ || !trackingToWorld)
        return;

    const gz::math::Pose3d headInWorld = *trackingToWorld * headInTracking;
    const auto previous = anchor.Pose();
    Locomotion::Config config = settings_.config;
    if (sprinting)
        config.speed *= settings_.sprintMultiplier;
    anchor.SetPose(Locomotion::Step(previous, headInWorld.Pos(),
                                    headInWorld.Rot().Yaw(), walk.x, walk.y,
                                    turnX, dt, config));

    // Log while the rig moves, at most once a second.
    const auto &moved = anchor.Pose();
    const bool moving = !(moved.Pos() == previous.Pos()) ||
                        !(moved.Rot() == previous.Rot());
    if (moving && nowSeconds - lastMoveLog_ >= 1.0)
    {
        lastMoveLog_ = nowSeconds;
        std::cout << "[XRMove] anchor=(" << moved.Pos().X() << ", "
                  << moved.Pos().Y() << ", " << moved.Pos().Z()
                  << ") yaw=" << moved.Rot().Yaw() * 180.0 / M_PI << " deg"
                  << std::endl;
    }
}

void LocomotionManager::Reset()
{
    lastUpdate_ = -1.0;
    lastMoveLog_ = -1e9;
}
}
