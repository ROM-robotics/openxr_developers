#include "core/tracking/TrackingOrigin.hh"

#include <cmath>
#include <iostream>

#include "core/tracking/CoordinateTransformer.hh"

namespace vr::core
{
void TrackingOrigin::Update(const gz::math::Pose3d &leftEye,
                            const gz::math::Pose3d &rightEye)
{
    if (neutral_ && !recenterRequested_)
        return;
    neutral_ = gz::math::Pose3d((leftEye.Pos() + rightEye.Pos()) * 0.5,
                                gz::math::Quaterniond(0, 0, leftEye.Rot().Yaw()));
    recenterRequested_ = false;
    std::cout << "[XRCamera] Tracking origin aligned to Gazebo world "
                 "anchor (0, 0, 2) m, neutral yaw "
              << leftEye.Rot().Yaw() * 180.0 / M_PI << " deg" << std::endl;
}

std::optional<gz::math::Pose3d> TrackingOrigin::TrackingToWorld(
    const WorldAnchor &anchor) const
{
    if (!neutral_)
        return std::nullopt;
    return CoordinateTransformer::TrackingToWorld(anchor.Pose(), *neutral_);
}
}
