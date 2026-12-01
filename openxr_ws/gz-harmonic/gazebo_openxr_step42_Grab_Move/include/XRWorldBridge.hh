#pragma once

#include <atomic>
#include <chrono>
#include <string>

#include <gz/math/Pose3.hh>
#include <gz/transport/Node.hh>

// Sends model poses to the Gazebo server through the UserCommands
// `/world/<name>/set_pose` service. The world name is discovered from the
// advertised services, so the bridge works with any world that loads the
// UserCommands system.
class XRWorldBridge
{
public:
    // Asynchronous; drops the request when too many are still in flight so a
    // slow server never builds a backlog of stale poses.
    bool SetPose(const std::string &model, const gz::math::Pose3d &pose);

    const std::string &Service() const { return service_; }

private:
    bool FindService();

    gz::transport::Node node_;
    std::string service_;
    std::atomic<int> inFlight_{0};
    std::atomic<bool> warnedRejected_{false};
    std::chrono::steady_clock::time_point lastSearch_{};
    bool warnedMissing_ = false;
};
