#pragma once

#include <array>
#include <string>

#include "core/tracking/ControllerMapper.hh"
#include "core/types/EntityId.hh"

namespace vr::core
{
enum class DashboardMode { Off, Wrist, Hud };
const char *Name(DashboardMode mode);
bool ParseDashboardMode(const std::string &name, DashboardMode &mode);

// Everything the simulator side has to draw for one frame. Produced by the
// core, drawn by the simulator driver (controller models, aim rays, highlight
// boxes) and by the XR driver (dashboard quad layer).
struct VisualizationState
{
    static constexpr double kRayLength = 2.0;

    std::array<ControllerMapper::HandWorld, 2> hands{};
    std::array<double, 2> rayLengths{kRayLength, kRayLength};

    std::array<EntityId, 2> hover{};  // hover highlight per hand (yellow)
    EntityId selected;                // selected, not held (green)
    EntityId grabbed;                 // held (cyan)

    std::string mode = "NAVIGATE";    // interaction mode indicator
    DashboardMode dashboard = DashboardMode::Wrist;
};
}
