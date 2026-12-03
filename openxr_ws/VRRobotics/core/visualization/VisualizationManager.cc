#include "core/visualization/VisualizationManager.hh"

#include <iostream>

namespace vr::core
{
const char *Name(DashboardMode mode)
{
    return mode == DashboardMode::Wrist ? "wrist"
        : (mode == DashboardMode::Hud ? "hud" : "off");
}

bool ParseDashboardMode(const std::string &name, DashboardMode &mode)
{
    if (name == "wrist")
        mode = DashboardMode::Wrist;
    else if (name == "hud")
        mode = DashboardMode::Hud;
    else if (name == "off")
        mode = DashboardMode::Off;
    else
        return false;
    return true;
}

DashboardMode VisualizationManager::CycleDashboard()
{
    dashboard_ = dashboard_ == DashboardMode::Wrist ? DashboardMode::Hud
        : (dashboard_ == DashboardMode::Hud ? DashboardMode::Off
                                            : DashboardMode::Wrist);
    std::cout << "[XRDashboard] mode " << Name(dashboard_) << std::endl;
    return dashboard_;
}

VisualizationState VisualizationManager::Build(
    const std::array<ControllerMapper::HandWorld, 2> &hands,
    const std::array<InteractionManager::HandResult, 2> &pointing,
    const EntityId &selected, const std::array<EntityId, 2> &held,
    const std::string &mode) const
{
    VisualizationState state;
    state.hands = hands;
    state.mode = mode;
    state.dashboard = dashboard_;
    for (unsigned int i = 0; i < 2; ++i)
    {
        // The ray ends at the object it hits.
        state.rayLengths[i] = pointing[i].hitDistance > 0.0
            ? pointing[i].hitDistance : VisualizationState::kRayLength;
        // The selected object already has its own highlight.
        state.hover[i] = pointing[i].hovered == selected ? EntityId()
                                                         : pointing[i].hovered;
    }
    state.grabbed = held[0].empty() ? held[1] : held[0];
    state.selected = state.grabbed.empty() ? selected : EntityId();
    return state;
}

}
