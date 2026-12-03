#include "simulators/gazebo_harmonic/gui/GazeboRobotTelemetrySource.hh"

namespace vr::gazebo
{
core::RobotState GazeboRobotTelemetrySource::Read(double)
{
    // TODO: subscribe to the topics listed in the header for modelName_ and
    // copy the latest messages here. Set origin to Live once data arrives.
    core::RobotState robot;
    robot.origin = core::RobotState::Origin::None;
    robot.name = modelName_;
    return robot;
}
}
