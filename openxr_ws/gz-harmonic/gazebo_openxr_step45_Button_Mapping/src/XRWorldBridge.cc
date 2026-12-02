#include "XRWorldBridge.hh"

#include <iostream>
#include <regex>
#include <vector>

#include <gz/msgs/boolean.pb.h>
#include <gz/msgs/pose.pb.h>
#include <gz/msgs/world_control.pb.h>

namespace
{
constexpr int kMaxInFlight = 3;
}

bool XRWorldBridge::FindService()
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
                            &XRWorldBridge::OnStats, this);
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

bool XRWorldBridge::SetPose(const std::string &model,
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

bool XRWorldBridge::TogglePause()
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

bool XRWorldBridge::ResetWorld()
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

void XRWorldBridge::OnStats(const gz::msgs::WorldStatistics &stats)
{
    paused_.store(stats.paused());
    hasStats_.store(true);
}
