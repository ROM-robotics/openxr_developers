#pragma once

#include <optional>

#include <gz/math/Pose3.hh>

#include "core/tracking/WorldAnchor.hh"

namespace vr::core
{
// The neutral head pose that defines "forward" in tracking space. It is taken
// from the first tracked frame and again on every recenter.
class TrackingOrigin
{
public:
    void RequestRecenter() { recenterRequested_ = true; }
    bool RecenterPending() const { return recenterRequested_; }

    // Aligns to the current head if no neutral pose exists yet or a recenter
    // was requested. Only the yaw of the head is kept: pitch and roll would
    // tilt the whole world when the head is not level at that moment.
    void Update(const gz::math::Pose3d &leftEye,
                const gz::math::Pose3d &rightEye);

    const std::optional<gz::math::Pose3d> &Neutral() const { return neutral_; }

    // Tracking space -> world, or nothing before the first alignment.
    std::optional<gz::math::Pose3d> TrackingToWorld(
        const WorldAnchor &anchor) const;

    void Reset()
    {
        neutral_.reset();
        recenterRequested_ = false;
    }

private:
    std::optional<gz::math::Pose3d> neutral_;
    bool recenterRequested_ = false;
};
}
