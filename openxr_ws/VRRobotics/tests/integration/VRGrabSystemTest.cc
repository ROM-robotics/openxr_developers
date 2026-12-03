#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <iostream>
#include <mutex>
#include <set>
#include <string>
#include <thread>

#include <gz/math/Pose3.hh>
#include <gz/msgs/pose.pb.h>
#include <gz/msgs/stringmsg.pb.h>
#include <gz/msgs/stringmsg_v.pb.h>
#include <gz/sim/Model.hh>
#include <gz/sim/Server.hh>
#include <gz/sim/TestFixture.hh>
#include <gz/sim/Util.hh>
#include <gz/sim/components/Name.hh>
#include <gz/sim/components/Pose.hh>
#include <gz/transport/Node.hh>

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
std::set<std::string> eligible;
void OnEligible(const gz::msgs::StringMsg_V &message)
{
    std::lock_guard<std::mutex> lock(mutex);
    eligible.clear();
    for (const auto &name : message.data())
        eligible.insert(name);
}
}

int main()
{
    gz::sim::TestFixture fixture(WORLD_FILE);
    gz::math::Pose3d boxPose, wallPose;
    fixture.OnPostUpdate([&](const gz::sim::UpdateInfo &,
                             const gz::sim::EntityComponentManager &ecm)
    {
        const auto box = ecm.EntityByComponents(gz::sim::components::Name("box"));
        const auto wall = ecm.EntityByComponents(gz::sim::components::Name("wall"));
        boxPose = gz::sim::worldPose(box, ecm);
        wallPose = gz::sim::worldPose(wall, ecm);
    }).Finalize();
    auto &server = *fixture.Server();

    gz::transport::Node node;
    REQUIRE(node.Subscribe("/xr/grab/eligible", OnEligible));
    auto hold = node.Advertise<gz::msgs::Pose>("/xr/grab/hold");
    auto release = node.Advertise<gz::msgs::StringMsg>("/xr/grab/release");
    REQUIRE(hold && release);

    const auto step = [&](int iterations) { server.Run(true, iterations, false); };
    const auto sendHold = [&](const std::string &name,
                              const gz::math::Pose3d &pose)
    {
        gz::msgs::Pose message;
        gz::msgs::Set(&message, pose);
        message.set_name(name);
        hold.Publish(message);
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    };
    const auto sendRelease = [&](const std::string &name)
    {
        gz::msgs::StringMsg message;
        message.set_data(name);
        release.Publish(message);
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    };

    // Only dynamic models with collision geometry can be grabbed.
    for (int i = 0; i < 20 && eligible.empty(); ++i)
    {
        step(5);
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    {
        std::lock_guard<std::mutex> lock(mutex);
        REQUIRE(eligible.count("box") == 1);
        REQUIRE(eligible.count("ground") == 0 && eligible.count("wall") == 0);
        REQUIRE(eligible.count("marker") == 0);
    }

    // Without a hold the box falls like any dynamic model.
    step(200);
    REQUIRE(boxPose.Pos().Z() < 2.9);

    // A held box stays where the hand puts it for a full second of simulated
    // time: gravity does not pile up speed against the pose commands.
    const gz::math::Pose3d target(1.0, 2.0, 5.0, 0.3, 0.2, 0.1);
    for (int i = 0; i < 25; ++i)
    {
        sendHold("box", target);
        step(40);
    }
    REQUIRE((boxPose.Pos() - target.Pos()).Length() < 0.02);
    REQUIRE(boxPose.Rot().Equal(target.Rot(), 0.02));

    // Static models cannot be moved by a hold.
    for (int i = 0; i < 5; ++i)
    {
        sendHold("wall", gz::math::Pose3d(0, 0, 9, 0, 0, 0));
        step(10);
    }
    REQUIRE((wallPose.Pos() - gz::math::Vector3d(4, 0, 1)).Length() < 1e-6);

    // Release at rest: the box starts from zero speed, so after 50 ms it has
    // only fallen a few millimetres instead of carrying built-up velocity.
    sendRelease("box");
    step(50);
    REQUIRE(boxPose.Pos().Z() > 4.95);
    step(500);
    REQUIRE(boxPose.Pos().Z() < 4.0);  // physics took over again

    // Throw: drag the box along +X at about 1 m/s, release it and it keeps
    // moving that way.
    gz::math::Pose3d pose(0, 0, 8, 0, 0, 0);
    for (int i = 0; i < 20; ++i)
    {
        sendHold("box", pose);
        pose.Pos().X() += 0.02;  // 0.02 m per ~20 ms
        step(5);
    }
    sendRelease("box");
    const double xAtRelease = boxPose.Pos().X();
    step(150);
    REQUIRE(boxPose.Pos().X() > xAtRelease + 0.05);
    REQUIRE(boxPose.Pos().Z() > 7.0);

    // Tracking loss: when the hold messages stop the box is released by the
    // timeout with zero velocity, not carried away.
    pose = gz::math::Pose3d(0, 0, 8, 0, 0, 0);
    for (int i = 0; i < 6; ++i)
    {
        pose.Pos().X() += 0.02;
        sendHold("box", pose);
        step(5);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    step(5);
    const double xAfterTimeout = boxPose.Pos().X();
    step(100);
    REQUIRE(std::abs(boxPose.Pos().X() - xAfterTimeout) < 0.02);

    std::cout << "VRGrabSystem test passed\n";
    return 0;
}
