#include <atomic>
#include <chrono>
#include <cmath>
#include <iostream>
#include <mutex>
#include <thread>

#include <gz/msgs/boolean.pb.h>
#include <gz/msgs/pose.pb.h>
#include <gz/msgs/world_control.pb.h>
#include <gz/msgs/world_stats.pb.h>
#include <gz/transport/Node.hh>

#include "simulators/gazebo_harmonic/gui/GazeboTransport.hh"

#define REQUIRE(condition)                                                    \
    do                                                                        \
    {                                                                         \
        if (!(condition))                                                     \
        {                                                                     \
            std::cerr << "Failed at line " << __LINE__ << ": " #condition     \
                      << '\n';                                                \
            return 1;                                                         \
        }                                                                     \
    } while (false)

namespace
{
std::mutex mutex;
gz::msgs::Pose received;
std::atomic<int> requests{0};
std::atomic<int> controlRequests{0};
std::atomic<bool> lastPauseRequest{false};

bool OnControl(const gz::msgs::WorldControl &request, gz::msgs::Boolean &reply)
{
    lastPauseRequest.store(request.pause());
    reply.set_data(true);
    ++controlRequests;
    return true;
}

bool OnSetPose(const gz::msgs::Pose &request, gz::msgs::Boolean &reply)
{
    std::lock_guard<std::mutex> lock(mutex);
    received = request;
    reply.set_data(true);
    ++requests;
    return true;
}
}

int main()
{
    gz::transport::Node server;
    REQUIRE(server.Advertise("/world/bridge_test/set_pose", OnSetPose));

    vr::gazebo::GazeboTransport bridge;
    const gz::math::Pose3d pose(1.5, -2.0, 3.25, 0.0, 0.0, 1.0);

    // The world name is discovered; the service shows up after discovery.
    const auto deadline = std::chrono::steady_clock::now() +
                          std::chrono::seconds(10);
    while (requests.load() == 0 && std::chrono::steady_clock::now() < deadline)
    {
        bridge.SetPose("box", pose);
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    REQUIRE(requests.load() > 0);
    REQUIRE(bridge.Service() == "/world/bridge_test/set_pose");

    std::lock_guard<std::mutex> lock(mutex);
    REQUIRE(received.name() == "box");
    REQUIRE(std::abs(received.position().x() - 1.5) < 1e-9);
    REQUIRE(std::abs(received.position().y() + 2.0) < 1e-9);
    REQUIRE(std::abs(received.position().z() - 3.25) < 1e-9);
    gz::math::Quaterniond q(received.orientation().w(),
                            received.orientation().x(),
                            received.orientation().y(),
                            received.orientation().z());
    REQUIRE(q.Equal(pose.Rot(), 1e-9));

    // Pause toggle: the bridge learns the state from the world statistics and
    // asks for the opposite.
    auto publisher =
        server.Advertise<gz::msgs::WorldStatistics>("/world/bridge_test/stats");
    REQUIRE(publisher);
    REQUIRE(server.Advertise("/world/bridge_test/control", OnControl));
    gz::msgs::WorldStatistics stats;
    stats.set_paused(false);
    const auto statsDeadline = std::chrono::steady_clock::now() +
                               std::chrono::seconds(10);
    while (!bridge.HasStats() &&
           std::chrono::steady_clock::now() < statsDeadline)
    {
        publisher.Publish(stats);
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    REQUIRE(bridge.HasStats() && !bridge.Paused());
    REQUIRE(bridge.TogglePause());
    for (int i = 0; i < 50 && controlRequests.load() == 0; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    REQUIRE(controlRequests.load() == 1 && lastPauseRequest.load());

    stats.set_paused(true);
    for (int i = 0; i < 50 && !bridge.Paused(); ++i)
    {
        publisher.Publish(stats);
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    REQUIRE(bridge.Paused());
    REQUIRE(bridge.TogglePause());
    for (int i = 0; i < 50 && controlRequests.load() < 2; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    REQUIRE(controlRequests.load() == 2 && !lastPauseRequest.load());

    // With the VRGrab plugin present (faked here) holds go to /xr/grab/hold,
    // releases to /xr/grab/release, and only listed models are eligible.
    REQUIRE(!bridge.PluginPresent() && bridge.IsEligible("wall"));
    REQUIRE(!bridge.TakeSnapshot().pluginPresent &&
            bridge.TakeSnapshot().IsEligible("wall"));
    std::atomic<int> holds{0};
    std::atomic<int> releases{0};
    std::mutex holdMutex;
    std::string heldName;
    std::function<void(const gz::msgs::Pose &)> onHold =
        [&](const gz::msgs::Pose &message)
        {
            std::lock_guard<std::mutex> guard(holdMutex);
            heldName = message.name();
            ++holds;
        };
    std::function<void(const gz::msgs::StringMsg &)> onRelease =
        [&](const gz::msgs::StringMsg &) { ++releases; };
    REQUIRE(server.Subscribe("/xr/grab/hold", onHold));
    REQUIRE(server.Subscribe("/xr/grab/release", onRelease));
    auto eligiblePub =
        server.Advertise<gz::msgs::StringMsg_V>("/xr/grab/eligible");
    REQUIRE(eligiblePub);
    gz::msgs::StringMsg_V names;
    names.add_data("box");
    for (int i = 0; i < 50 && !bridge.PluginPresent(); ++i)
    {
        eligiblePub.Publish(names);
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    REQUIRE(bridge.PluginPresent());
    REQUIRE(bridge.IsEligible("box") && !bridge.IsEligible("wall"));
    // The render thread reads the same through one snapshot per frame.
    const auto snapshot = bridge.TakeSnapshot();
    REQUIRE(snapshot.pluginPresent && snapshot.IsEligible("box") &&
            !snapshot.IsEligible("wall"));
    const int posesBefore = requests.load();
    for (int i = 0; i < 50 && holds.load() == 0; ++i)
    {
        bridge.HoldObject("box", pose);
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    REQUIRE(holds.load() > 0 && requests.load() == posesBefore);
    {
        std::lock_guard<std::mutex> guard(holdMutex);
        REQUIRE(heldName == "box");
    }
    for (int i = 0; i < 50 && releases.load() == 0; ++i)
    {
        bridge.ReleaseObject("box");
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    REQUIRE(releases.load() > 0);

    std::cout << "GazeboTransport test passed\n";
    return 0;
}
