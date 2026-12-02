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

#include "XRWorldBridge.hh"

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

    XRWorldBridge bridge;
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

    std::cout << "XRWorldBridge test passed\n";
    return 0;
}
