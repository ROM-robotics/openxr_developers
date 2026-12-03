#pragma once

#include <string>
#include <utility>

#include "core/visualization/dashboard/RobotTelemetrySource.hh"

namespace vr::gazebo
{
// Skeleton for the real robot. It reports "no robot" until the TODO in the
// .cc is filled in. Planned inputs, all through gz-transport:
//   position, velocities : /model/<name>/odometry or the world pose stream
//   joint angles         : /world/<world>/model/<name>/joint_state
//   battery              : /model/<name>/battery/<battery>/state
//   collision            : contact sensor topic of the robot links
//   motor temperature    : a custom topic published by the robot controller
class GazeboRobotTelemetrySource : public core::RobotTelemetrySource
{
public:
    explicit GazeboRobotTelemetrySource(std::string modelName = "robot")
        : modelName_(std::move(modelName)) {}
    const char *Name() const override { return "gazebo"; }
    core::RobotState Read(double timeSeconds) override;

private:
    std::string modelName_;
};
}
