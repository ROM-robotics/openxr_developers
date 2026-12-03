#pragma once

#include <chrono>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <vector>

#include <gz/math/Pose3.hh>
#include <gz/math/Vector3.hh>
#include <gz/msgs/pose.pb.h>
#include <gz/msgs/stringmsg.pb.h>
#include <gz/sim/System.hh>
#include <gz/transport/Node.hh>

namespace xr
{
// Server-side half of the VR grab. The GUI plugin streams the pose a model
// should have while the user holds it; this system applies it as a temporary
// kinematic hold: every step it sets the model pose and zeroes the link
// velocities, so gravity and contacts cannot build up speed while the object is
// in the hand. When the hold ends the model is handed the hand's velocity and
// ordinary physics takes over again.
//
// Topics (gz-transport):
//   /xr/grab/hold      gz.msgs.Pose        name + wanted world pose, a few times
//                                          per frame while held
//   /xr/grab/release   gz.msgs.StringMsg   model name; throws with hand speed
//   /xr/grab/eligible  gz.msgs.StringMsg_V models that can be grabbed, 1 Hz
//
// A hold that stops arriving (tracking loss, crash) ends by itself after
// kHoldTimeout with zero velocity.
class VRGrabSystem : public gz::sim::System,
                     public gz::sim::ISystemConfigure,
                     public gz::sim::ISystemPreUpdate
{
public:
    static constexpr double kHoldTimeout = 0.3;   // s without a hold message
    static constexpr double kMaxThrowSpeed = 4.0; // m/s

    void Configure(const gz::sim::Entity &entity,
                   const std::shared_ptr<const sdf::Element> &sdf,
                   gz::sim::EntityComponentManager &ecm,
                   gz::sim::EventManager &events) override;
    void PreUpdate(const gz::sim::UpdateInfo &info,
                   gz::sim::EntityComponentManager &ecm) override;

private:
    using Clock = std::chrono::steady_clock;

    struct Hold
    {
        gz::math::Pose3d pose;
        gz::math::Vector3d velocity;  // smoothed hand velocity
        Clock::time_point lastMessage;
        bool fresh = false;           // a new pose has arrived
    };

    void OnHold(const gz::msgs::Pose &message);
    void OnRelease(const gz::msgs::StringMsg &message);
    bool Grabbable(const gz::sim::Entity &model,
                   const gz::sim::EntityComponentManager &ecm) const;
    void PublishEligible(const gz::sim::EntityComponentManager &ecm);

    gz::transport::Node node_;
    gz::transport::Node::Publisher eligiblePub_;
    std::mutex mutex_;
    std::map<std::string, Hold> holds_;
    std::set<std::string> released_;  // explicit releases not yet applied
    Clock::time_point lastEligible_{};
    std::vector<gz::sim::Entity> pendingClear_;
};
}
