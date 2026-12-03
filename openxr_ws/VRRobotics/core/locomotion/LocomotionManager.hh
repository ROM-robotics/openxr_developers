#pragma once

#include <optional>

#include <gz/math/Pose3.hh>

#include "core/locomotion/Locomotion.hh"
#include "core/tracking/WorldAnchor.hh"
#include "core/types/InputFrame.hh"

namespace vr::core
{
// Thumbstick walking, turning and sprinting. Moves the world anchor; the
// motion maths is in Locomotion.hh. Teleporting (Phase 9) will live here too.
class LocomotionManager
{
public:
    struct Settings
    {
        Locomotion::Config config;       // walk speed, turn rate, deadzone
        double sprintMultiplier = 2.5;
    };

    void SetSettings(const Settings &settings) { settings_ = settings; }
    const Settings &GetSettings() const { return settings_; }
    void SetEnabled(bool enabled) { enabled_ = enabled; }

    // `headInTracking` is the head (left eye) pose in tracking space.
    void Update(WorldAnchor &anchor,
                const std::optional<gz::math::Pose3d> &trackingToWorld,
                const gz::math::Pose3d &headInTracking, Axis2 walk,
                float turnX, bool sprinting, double nowSeconds);
    void Reset();

private:
    Settings settings_;
    bool enabled_ = true;
    double lastUpdate_ = -1.0;
    double lastMoveLog_ = -1e9;
};
}
