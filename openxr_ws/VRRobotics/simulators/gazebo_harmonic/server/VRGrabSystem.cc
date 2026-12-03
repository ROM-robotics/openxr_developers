#include "simulators/gazebo_harmonic/server/VRGrabSystem.hh"

#include <algorithm>
#include <iostream>
#include <vector>

#include <gz/msgs/pose.pb.h>
#include <gz/msgs/stringmsg.pb.h>
#include <gz/msgs/stringmsg_v.pb.h>
#include <gz/plugin/Register.hh>
#include <gz/sim/Link.hh>
#include <gz/sim/Model.hh>
#include <gz/sim/Util.hh>
#include <gz/sim/components/Model.hh>
#include <gz/sim/components/AngularVelocityCmd.hh>
#include <gz/sim/components/LinearVelocityCmd.hh>
#include <gz/sim/components/Name.hh>
#include <gz/sim/components/Static.hh>

namespace xr
{
void VRGrabSystem::Configure(const gz::sim::Entity &,
                             const std::shared_ptr<const sdf::Element> &,
                             gz::sim::EntityComponentManager &,
                             gz::sim::EventManager &)
{
    node_.Subscribe("/xr/grab/hold", &VRGrabSystem::OnHold, this);
    node_.Subscribe("/xr/grab/release", &VRGrabSystem::OnRelease, this);
    eligiblePub_ = node_.Advertise<gz::msgs::StringMsg_V>("/xr/grab/eligible");
    std::cout << "[VRGrab] Ready on /xr/grab/{hold,release,eligible}"
              << std::endl;
}

void VRGrabSystem::OnHold(const gz::msgs::Pose &message)
{
    const gz::math::Pose3d pose = gz::msgs::Convert(message);
    const auto now = Clock::now();
    std::lock_guard<std::mutex> lock(mutex_);
    auto found = holds_.find(message.name());
    if (found == holds_.end())
    {
        Hold hold;
        hold.pose = pose;
        hold.lastMessage = now;
        hold.fresh = true;
        holds_[message.name()] = hold;
        return;
    }
    Hold &hold = found->second;
    const double dt = std::chrono::duration<double>(now - hold.lastMessage).count();
    // Hand velocity from consecutive poses, smoothed against jitter.
    if (dt > 0.002)
    {
        const gz::math::Vector3d raw = (pose.Pos() - hold.pose.Pos()) / dt;
        hold.velocity = hold.velocity * 0.5 + raw * 0.5;
    }
    hold.pose = pose;
    hold.lastMessage = now;
    hold.fresh = true;
}

void VRGrabSystem::OnRelease(const gz::msgs::StringMsg &message)
{
    std::lock_guard<std::mutex> lock(mutex_);
    released_.insert(message.data());
}

bool VRGrabSystem::Grabbable(const gz::sim::Entity &entity,
                             const gz::sim::EntityComponentManager &ecm) const
{
    // Top-level, non-static models that have something to collide with.
    const auto *isStatic = ecm.Component<gz::sim::components::Static>(entity);
    if (isStatic && isStatic->Data())
        return false;
    const gz::sim::Model model(entity);
    for (const auto &link : model.Links(ecm))
    {
        if (gz::sim::Link(link).Collisions(ecm).size() > 0)
            return true;
    }
    return false;
}

void VRGrabSystem::PublishEligible(const gz::sim::EntityComponentManager &ecm)
{
    gz::msgs::StringMsg_V names;
    ecm.Each<gz::sim::components::Model, gz::sim::components::Name>(
        [&](const gz::sim::Entity &entity, const gz::sim::components::Model *,
            const gz::sim::components::Name *name) {
            if (Grabbable(entity, ecm))
                names.add_data(name->Data());
            return true;
        });
    eligiblePub_.Publish(names);
}

void VRGrabSystem::PreUpdate(const gz::sim::UpdateInfo &info,
                             gz::sim::EntityComponentManager &ecm)
{
    const auto now = Clock::now();
    if (lastEligible_.time_since_epoch().count() == 0 ||
        now - lastEligible_ > std::chrono::seconds(1))
    {
        lastEligible_ = now;
        PublishEligible(ecm);
    }
    (void)info;

    // A velocity command stays active until it is removed, so the ones given
    // at release (one step ago) must go now or they would keep cancelling
    // gravity.
    for (const auto &link : pendingClear_)
    {
        ecm.RemoveComponent<gz::sim::components::LinearVelocityCmd>(link);
        ecm.RemoveComponent<gz::sim::components::AngularVelocityCmd>(link);
    }
    pendingClear_.clear();

    // Copy the shared state out so the transport thread is never blocked.
    std::map<std::string, Hold> holds;
    std::set<std::string> released;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        holds = holds_;
        released.swap(released_);
        for (auto &entry : holds_)
            entry.second.fresh = false;
    }

    const gz::math::Vector3d zero(0, 0, 0);
    std::vector<std::string> finished;
    for (auto &entry : holds)
    {
        const std::string &name = entry.first;
        Hold &hold = entry.second;
        const gz::sim::Entity entity =
            ecm.EntityByComponents(gz::sim::components::Name(name),
                                   gz::sim::components::Model());
        if (entity == gz::sim::kNullEntity || !Grabbable(entity, ecm))
        {
            finished.push_back(name);
            continue;
        }
        gz::sim::Model model(entity);

        const double age = std::chrono::duration<double>(
            now - hold.lastMessage).count();
        const bool explicitRelease = released.count(name) > 0;
        if (explicitRelease || age > kHoldTimeout)
        {
            // A throw needs a fresh hand velocity; a timeout means the hand
            // is not being tracked, so the object just stops.
            gz::math::Vector3d velocity = zero;
            if (explicitRelease && age < 0.1)
            {
                velocity = hold.velocity;
                if (velocity.Length() > kMaxThrowSpeed)
                    velocity = velocity.Normalized() * kMaxThrowSpeed;
            }
            for (const auto &link : model.Links(ecm))
            {
                gz::sim::Link(link).SetLinearVelocity(ecm, velocity);
                gz::sim::Link(link).SetAngularVelocity(ecm, zero);
                pendingClear_.push_back(link);
            }
            finished.push_back(name);
            continue;
        }

        model.SetWorldPoseCmd(ecm, hold.pose);
        for (const auto &link : model.Links(ecm))
        {
            gz::sim::Link(link).SetLinearVelocity(ecm, zero);
            gz::sim::Link(link).SetAngularVelocity(ecm, zero);
        }
    }

    if (!finished.empty())
    {
        std::lock_guard<std::mutex> lock(mutex_);
        for (const auto &name : finished)
            holds_.erase(name);
    }
}
}

GZ_ADD_PLUGIN(xr::VRGrabSystem, gz::sim::System,
              xr::VRGrabSystem::ISystemConfigure,
              xr::VRGrabSystem::ISystemPreUpdate)
GZ_ADD_PLUGIN_ALIAS(xr::VRGrabSystem, "xr::VRGrabSystem")
