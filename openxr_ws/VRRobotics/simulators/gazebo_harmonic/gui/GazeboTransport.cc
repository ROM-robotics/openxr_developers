#include "simulators/gazebo_harmonic/gui/GazeboTransport.hh"

#include <iostream>
#include <regex>
#include <vector>

#include <gz/msgs/boolean.pb.h>
#include <gz/msgs/pose.pb.h>
#include <gz/msgs/world_control.pb.h>

namespace vr::gazebo
{
namespace
{
constexpr int kMaxInFlight = 3;
// The plugin publishes at 1 Hz; this long without a message means it is gone.
constexpr long long kPluginTimeoutMs = 3500;

long long NowMs()
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}
}

GazeboTransport::GazeboTransport()
{
    holdPub_ = node_.Advertise<gz::msgs::Pose>("/xr/grab/hold");
    releasePub_ = node_.Advertise<gz::msgs::StringMsg>("/xr/grab/release");
    node_.Subscribe("/xr/grab/eligible", &GazeboTransport::OnEligible, this);
}

void GazeboTransport::OnEligible(const gz::msgs::StringMsg_V &models)
{
    auto names = std::make_shared<const std::set<std::string>>(
        models.data().begin(), models.data().end());
    {
        std::lock_guard<std::mutex> lock(eligibleMutex_);
        eligible_ = std::move(names);
    }
    lastEligibleMs_.store(NowMs());
}

bool GazeboTransport::PluginPresent() const
{
    const auto last = lastEligibleMs_.load();
    return last != 0 && NowMs() - last < kPluginTimeoutMs;
}

bool GazeboTransport::IsEligible(const std::string &model) const
{
    if (!PluginPresent())
        return true;
    std::lock_guard<std::mutex> lock(eligibleMutex_);
    return eligible_->count(model) > 0;
}

GazeboTransport::Snapshot GazeboTransport::TakeSnapshot() const
{
    Snapshot snapshot;
    snapshot.pluginPresent = PluginPresent();
    {
        std::lock_guard<std::mutex> lock(eligibleMutex_);
        snapshot.eligible = eligible_;
    }
    snapshot.hasStats = hasStats_.load();
    snapshot.paused = paused_.load();
    return snapshot;
}

bool GazeboTransport::HoldObject(const std::string &model,
                               const gz::math::Pose3d &pose)
{
    if (!PluginPresent())
        return SetPose(model, pose);
    gz::msgs::Pose message;
    message.set_name(model);
    message.mutable_position()->set_x(pose.Pos().X());
    message.mutable_position()->set_y(pose.Pos().Y());
    message.mutable_position()->set_z(pose.Pos().Z());
    message.mutable_orientation()->set_x(pose.Rot().X());
    message.mutable_orientation()->set_y(pose.Rot().Y());
    message.mutable_orientation()->set_z(pose.Rot().Z());
    message.mutable_orientation()->set_w(pose.Rot().W());
    return holdPub_.Publish(message);
}

bool GazeboTransport::ReleaseObject(const std::string &model)
{
    if (!PluginPresent())
        return false;
    gz::msgs::StringMsg message;
    message.set_data(model);
    return releasePub_.Publish(message);
}

bool GazeboTransport::FindService()
{
    if (!service_.empty())
        return true;
    // Service discovery is cheap but not free; search at most once a second.
    const auto now = std::chrono::steady_clock::now();
    if (lastSearch_.time_since_epoch().count() != 0 &&
        now - lastSearch_ < std::chrono::seconds(1))
        return false;
    lastSearch_ = now;

    std::vector<std::string> services;
    node_.ServiceList(services);
    const std::regex pattern("^/world/([^/]+)/set_pose$");
    for (const auto &service : services)
    {
        std::smatch match;
        if (std::regex_match(service, match, pattern))
        {
            service_ = service;
            world_ = match[1].str();
            std::cout << "[XRGrab] World bridge using " << service_
                      << std::endl;
            node_.Subscribe("/world/" + world_ + "/stats",
                            &GazeboTransport::OnStats, this);
            return true;
        }
    }
    if (!warnedMissing_)
    {
        warnedMissing_ = true;
        std::cerr << "[XRGrab] No /world/<name>/set_pose service yet; the "
                     "world needs the UserCommands system" << std::endl;
    }
    return false;
}

bool GazeboTransport::SetPose(const std::string &model,
                            const gz::math::Pose3d &pose)
{
    if (!FindService() || inFlight_.load() >= kMaxInFlight)
        return false;

    gz::msgs::Pose request;
    request.set_name(model);
    request.mutable_position()->set_x(pose.Pos().X());
    request.mutable_position()->set_y(pose.Pos().Y());
    request.mutable_position()->set_z(pose.Pos().Z());
    request.mutable_orientation()->set_x(pose.Rot().X());
    request.mutable_orientation()->set_y(pose.Rot().Y());
    request.mutable_orientation()->set_z(pose.Rot().Z());
    request.mutable_orientation()->set_w(pose.Rot().W());

    ++inFlight_;
    std::function<void(const gz::msgs::Boolean &, const bool)> done =
        [this](const gz::msgs::Boolean &reply, const bool result)
        {
            --inFlight_;
            if ((!result || !reply.data()) && !warnedRejected_.exchange(true))
                std::cerr << "[XRGrab] set_pose was rejected" << std::endl;
        };
    if (!node_.Request(service_, request, done))
    {
        --inFlight_;
        return false;
    }
    return true;
}

bool GazeboTransport::TogglePause()
{
    if (!FindService() || !hasStats_.load())
        return false;
    gz::msgs::WorldControl request;
    request.set_pause(!paused_.load());
    const std::string service = "/world/" + world_ + "/control";
    std::function<void(const gz::msgs::Boolean &, const bool)> done =
        [](const gz::msgs::Boolean &reply, const bool result)
        {
            if (!result || !reply.data())
                std::cerr << "[XRSim] pause request was rejected" << std::endl;
        };
    if (!node_.Request(service, request, done))
        return false;
    std::cout << "[XRSim] " << (request.pause() ? "pause" : "play")
              << " requested" << std::endl;
    return true;
}

bool GazeboTransport::ResetWorld()
{
    if (!FindService())
        return false;
    gz::msgs::WorldControl request;
    request.mutable_reset()->set_all(true);
    std::function<void(const gz::msgs::Boolean &, const bool)> done =
        [](const gz::msgs::Boolean &reply, const bool result)
        {
            if (!result || !reply.data())
                std::cerr << "[XRSim] reset was rejected" << std::endl;
        };
    if (!node_.Request("/world/" + world_ + "/control", request, done))
        return false;
    std::cout << "[XRSim] world reset requested" << std::endl;
    return true;
}

void GazeboTransport::OnStats(const gz::msgs::WorldStatistics &stats)
{
    paused_.store(stats.paused());
    hasStats_.store(true);
}
}
