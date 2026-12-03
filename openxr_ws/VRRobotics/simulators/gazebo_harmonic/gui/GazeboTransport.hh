#pragma once

#include <atomic>
#include <chrono>
#include <memory>
#include <mutex>
#include <set>
#include <string>

#include <gz/math/Pose3.hh>
#include <gz/msgs/pose.pb.h>
#include <gz/msgs/stringmsg.pb.h>
#include <gz/msgs/stringmsg_v.pb.h>
#include <gz/msgs/world_stats.pb.h>
#include <gz/transport/Node.hh>

namespace vr::gazebo
{
// gz-transport link between the GUI process and the Gazebo server (formerly
// XRWorldBridge). Contract (REFACTOR.md section 4), never renamed:
//   /xr/grab/hold        gz.msgs.Pose           GUI -> server
//   /xr/grab/release     gz.msgs.StringMsg      GUI -> server
//   /xr/grab/eligible    gz.msgs.StringMsg_V    server -> GUI
//   /world/<w>/set_pose  service                GUI -> server
//   /world/<w>/control   service                GUI -> server (pause, reset)
//   /world/<w>/stats     gz.msgs.WorldStatistics server -> GUI
// The world name is discovered from the advertised services. Requests are
// asynchronous; callbacks only write the shared snapshot (thread rule 4).
class GazeboTransport
{
public:
    // What the render thread reads once per frame.
    struct Snapshot
    {
        bool pluginPresent = false;
        std::shared_ptr<const std::set<std::string>> eligible;
        bool hasStats = false;
        bool paused = false;

        // Everything is eligible without the VRGrab plugin.
        bool IsEligible(const std::string &model) const
        {
            return !pluginPresent || (eligible && eligible->count(model) > 0);
        }
    };

    GazeboTransport();

    Snapshot TakeSnapshot() const;

    // Asynchronous; drops the request when too many are still in flight so a
    // slow server never builds a backlog of stale poses.
    bool SetPose(const std::string &model, const gz::math::Pose3d &pose);

    // True while the VRGrab server plugin is answering on /xr/grab/eligible.
    bool PluginPresent() const;
    // Holds a model at a pose until ReleaseObject. With the VRGrab plugin the
    // server keeps the model kinematic and lets physics resume on release;
    // without it every call is a plain set_pose.
    bool HoldObject(const std::string &model, const gz::math::Pose3d &pose);
    // Lets go of a held model (the plugin applies the hand velocity).
    bool ReleaseObject(const std::string &model);
    // Models that can be grabbed. Everything is eligible without the plugin.
    bool IsEligible(const std::string &model) const;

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
    void OnEligible(const gz::msgs::StringMsg_V &models);

    gz::transport::Node node_;
    gz::transport::Node::Publisher holdPub_;
    gz::transport::Node::Publisher releasePub_;
    mutable std::mutex eligibleMutex_;
    std::shared_ptr<const std::set<std::string>> eligible_ =
        std::make_shared<const std::set<std::string>>();
    std::atomic<long long> lastEligibleMs_{0};
    std::string service_;
    std::string world_;
    std::atomic<bool> hasStats_{false};
    std::atomic<bool> paused_{false};
    std::atomic<int> inFlight_{0};
    std::atomic<bool> warnedRejected_{false};
    std::chrono::steady_clock::time_point lastSearch_{};
    bool warnedMissing_ = false;
};
}
