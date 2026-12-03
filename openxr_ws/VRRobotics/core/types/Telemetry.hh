#pragma once

#include <string>
#include <vector>

namespace vr::core
{
// Plain data shown on the VR dashboard. Nothing here depends on Gazebo, Qt or
// OpenXR, so a telemetry source can fill it from any origin (Gazebo topics,
// ROS, a real robot) and the renderer only needs these structs.

struct Vec3
{
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

struct JointState
{
    std::string name;
    double angleRad = 0.0;
    double minRad = -3.14159265358979;
    double maxRad = 3.14159265358979;
};

struct MotorState
{
    std::string name;
    double temperatureC = 0.0;
};

struct BatteryState
{
    double percent = 0.0;   // 0..100
    double voltage = 0.0;   // V
    double currentA = 0.0;  // A, positive while discharging
    bool charging = false;
};

struct CollisionState
{
    bool inCollision = false;
    std::vector<std::string> contacts;  // names of the colliding entities
};

// Everything about the robot itself.
struct RobotState
{
    enum class Origin { None, Sample, Live };

    Origin origin = Origin::None;
    std::string name;
    Vec3 position;          // world frame, m
    Vec3 linearVelocity;    // m/s
    Vec3 angularVelocity;   // rad/s
    std::vector<JointState> joints;
    std::vector<MotorState> motors;
    BatteryState battery;
    CollisionState collision;
};

// Health of the machine and the VR pipeline.
struct SystemState
{
    double cpuPercent = -1.0;      // < 0 means unavailable
    double gpuPercent = -1.0;
    double gpuMemUsedMb = -1.0;
    double gpuMemTotalMb = -1.0;
    double fps = 0.0;              // VR loop rate
    double frameTimeMs = 0.0;      // cost of one VR frame on the CPU
    double budgetMs = 0.0;         // 1000 / display refresh rate
    double networkLatencyMs = -1.0;
};

struct DashboardData
{
    RobotState robot;
    SystemState system;
    double timeSeconds = 0.0;
    std::string interactionMode;  // mode indicator, e.g. "NAVIGATE"
};
}
