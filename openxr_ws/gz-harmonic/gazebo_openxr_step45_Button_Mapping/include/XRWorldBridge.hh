#pragma once

#include <atomic>
#include <chrono>
#include <string>

#include <gz/math/Pose3.hh>
#include <gz/msgs/world_stats.pb.h>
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

    // Pauses a running simulation or resumes a paused one. Needs the world
    // statistics to know the current state, so it does nothing before the
    // first statistics message arrives.
    bool TogglePause();

    // Puts every model back to its starting pose (like the GUI reset button).
    bool ResetWorld();

    bool HasStats() const { return hasStats_.load(); }
    // Finds the world and subscribes to its statistics; cheap to call often.
    bool Connect() { return FindService(); }
    bool Paused() const { return paused_.load(); }

    const std::string &Service() const { return service_; }

private:
    bool FindService();
    void OnStats(const gz::msgs::WorldStatistics &stats);

    gz::transport::Node node_;
    std::string service_;
    std::string world_;
    std::atomic<bool> hasStats_{false};
    std::atomic<bool> paused_{false};
    std::atomic<int> inFlight_{0};
    std::atomic<bool> warnedRejected_{false};
    std::chrono::steady_clock::time_point lastSearch_{};
    bool warnedMissing_ = false;
};
