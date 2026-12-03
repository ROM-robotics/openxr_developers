#include "core/visualization/dashboard/RobotTelemetrySource.hh"

#include <cmath>

namespace vr::core
{

RobotState SampleRobotTelemetrySource::Read(double t)
{
    RobotState robot;
    robot.origin = RobotState::Origin::Sample;
    robot.name = "sample_robot";

    // A robot driving a circle of 3 m radius at 0.6 m/s around (5, 0).
    constexpr double kRadius = 3.0;
    constexpr double kSpeed = 0.6;
    const double omega = kSpeed / kRadius;
    const double phase = omega * t;
    robot.position = {5.0 + kRadius * std::cos(phase),
                      kRadius * std::sin(phase), 0.15};
    robot.linearVelocity = {-kSpeed * std::sin(phase),
                            kSpeed * std::cos(phase), 0.0};
    robot.angularVelocity = {0.0, 0.0, omega};

    // A six-joint arm moving at different rates inside each joint's range.
    static const char *kJoints[] = {"shoulder_pan", "shoulder_lift", "elbow",
                                    "wrist_1", "wrist_2", "wrist_3"};
    static const double kRange[] = {3.1, 1.6, 2.4, 3.1, 2.0, 3.1};
    for (int i = 0; i < 6; ++i)
    {
        JointState joint;
        joint.name = kJoints[i];
        joint.minRad = -kRange[i];
        joint.maxRad = kRange[i];
        joint.angleRad = kRange[i] * 0.8 * std::sin(0.3 * (i + 1) * t + i);
        robot.joints.push_back(joint);
    }

    // Motors warm up under load and cool down again over about a minute.
    static const char *kMotors[] = {"left_wheel", "right_wheel", "arm_base",
                                    "arm_elbow"};
    for (int i = 0; i < 4; ++i)
    {
        MotorState motor;
        motor.name = kMotors[i];
        motor.temperatureC =
            45.0 + 22.0 * (0.5 + 0.5 * std::sin(0.1 * t + 1.3 * i));
        robot.motors.push_back(motor);
    }

    // The battery drains 1 % per 10 s and starts again from full.
    robot.battery.percent = 100.0 - std::fmod(t / 10.0, 100.0);
    robot.battery.voltage = 21.0 + 3.6 * robot.battery.percent / 100.0;
    robot.battery.currentA = 4.0 + std::sin(0.5 * t);
    robot.battery.charging = false;

    // A short collision every 20 s.
    if (std::fmod(t, 20.0) > 17.0)
    {
        robot.collision.inCollision = true;
        robot.collision.contacts = {"box"};
    }
    return robot;
}

double SampleNetworkLatencyProbe::LatencyMs(double t)
{
    return 12.0 + 4.0 * std::sin(0.7 * t) + 1.5 * std::sin(3.1 * t);
}
}
