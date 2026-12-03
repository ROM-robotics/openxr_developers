#include <cmath>
#include <iostream>

#include "core/visualization/dashboard/RobotTelemetrySource.hh"
#include "platform/linux/LinuxSystemTelemetry.hh"
#include "simulators/gazebo_harmonic/gui/GazeboRobotTelemetrySource.hh"

using namespace vr::core;
using vr::gazebo::GazeboRobotTelemetrySource;
using SystemMonitor = vr::platform::LinuxSystemTelemetry;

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

int main()
{
    // The sample robot fills every field the dashboard shows.
    SampleRobotTelemetrySource sample;
    const RobotState robot = sample.Read(12.0);
    REQUIRE(robot.origin == RobotState::Origin::Sample);
    REQUIRE(robot.joints.size() == 6 && robot.motors.size() == 4);
    REQUIRE(robot.battery.percent > 0.0 && robot.battery.percent < 100.0);
    for (const auto &joint : robot.joints)
        REQUIRE(joint.angleRad >= joint.minRad && joint.angleRad <= joint.maxRad);

    // Velocity matches the circle: speed 0.6 m/s, tangent to the position.
    const double speed = std::sqrt(
        robot.linearVelocity.x * robot.linearVelocity.x +
        robot.linearVelocity.y * robot.linearVelocity.y);
    REQUIRE(std::abs(speed - 0.6) < 1e-9);
    const double radial = (robot.position.x - 5.0) * robot.linearVelocity.x +
                          robot.position.y * robot.linearVelocity.y;
    REQUIRE(std::abs(radial) < 1e-9);

    // Collisions only in the last 3 s of every 20 s.
    REQUIRE(!sample.Read(5.0).collision.inCollision);
    REQUIRE(sample.Read(18.0).collision.inCollision);
    REQUIRE(!sample.Read(21.0).collision.inCollision);

    // The Gazebo skeleton reports no robot until it is implemented.
    GazeboRobotTelemetrySource gazebo("my_robot");
    const RobotState none = gazebo.Read(1.0);
    REQUIRE(none.origin == RobotState::Origin::None && none.name == "my_robot");

    // CPU load from two /proc/stat samples; a zero or reversed interval is 0.
    REQUIRE(std::abs(SystemMonitor::CpuPercent(100, 400, 150, 500) - 50.0) < 1e-9);
    REQUIRE(SystemMonitor::CpuPercent(100, 400, 100, 400) == 0.0);
    REQUIRE(SystemMonitor::CpuPercent(100, 400, 50, 300) == 0.0);

    // The monitor reads real CPU load: the first sample only primes it.
    SystemMonitor monitor;
    SystemState state;
    monitor.Sample(state);
    monitor.Sample(state);
    REQUIRE(state.cpuPercent >= 0.0 && state.cpuPercent <= 100.0);

    SampleNetworkLatencyProbe probe;
    for (double t = 0.0; t < 20.0; t += 0.5)
        REQUIRE(probe.LatencyMs(t) > 5.0 && probe.LatencyMs(t) < 25.0);

    std::cout << "Telemetry tests passed\n";
    return 0;
}
