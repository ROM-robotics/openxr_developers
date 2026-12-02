#pragma once

#include <memory>
#include <string>
#include <utility>

#include "Telemetry.hh"

// A robot telemetry source fills RobotState. The world has no robot yet, so
// the sources below are samples and skeletons to be completed once a robot
// exists. Implement Read() in a new subclass and add it to
// MakeRobotTelemetrySource().
class RobotTelemetrySource
{
public:
    virtual ~RobotTelemetrySource() = default;
    virtual const char *Name() const = 0;
    // Called a few times a second from the dashboard worker thread.
    virtual RobotState Read(double timeSeconds) = 0;
};

// Animated demo values so the dashboard can be seen and tuned in VR before a
// robot exists. Every value is invented; the dashboard marks it SAMPLE DATA.
class SampleRobotTelemetrySource : public RobotTelemetrySource
{
public:
    const char *Name() const override { return "sample"; }
    RobotState Read(double timeSeconds) override;
};

// Skeleton for the real robot. It reports "no robot" until the TODOs in
// GazeboRobotTelemetrySource.cc are filled in. Planned inputs, all through
// gz-transport (the plugin already uses it for XRWorldBridge):
//   position, velocities : /model/<name>/odometry or the world pose stream
//   joint angles         : /world/<world>/model/<name>/joint_state
//   battery              : /model/<name>/battery/<battery>/state
//   collision            : contact sensor topic of the robot links
//   motor temperature    : a custom topic published by the robot controller
class GazeboRobotTelemetrySource : public RobotTelemetrySource
{
public:
    explicit GazeboRobotTelemetrySource(std::string modelName = "robot")
        : modelName_(std::move(modelName)) {}
    const char *Name() const override { return "gazebo"; }
    RobotState Read(double timeSeconds) override;

private:
    std::string modelName_;
};

// Source chosen by GZ_OPENXR_DASHBOARD_SOURCE ("sample" by default, or
// "gazebo"). GZ_OPENXR_DASHBOARD_MODEL names the model for "gazebo".
std::unique_ptr<RobotTelemetrySource> MakeRobotTelemetrySource();
