#pragma once

#include <gz/math/Pose3.hh>

namespace vr::core
{
// Where tracking space is placed in the Gazebo world. Locomotion moves it,
// which carries the eyes, controllers and any held object along.
class WorldAnchor
{
public:
    static inline const gz::math::Pose3d kDefault{0, 0, 2.0, 0, 0, 0};

    const gz::math::Pose3d &Pose() const { return pose_; }
    void SetPose(const gz::math::Pose3d &pose) { pose_ = pose; }
    void Reset() { pose_ = kDefault; }

private:
    gz::math::Pose3d pose_ = kDefault;
};
}
