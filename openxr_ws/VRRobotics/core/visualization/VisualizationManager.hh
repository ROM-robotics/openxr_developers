#pragma once

#include <array>

#include "core/interaction/InteractionManager.hh"
#include "core/visualization/VisualizationState.hh"

namespace vr::core
{
// Decides what is drawn: controller models and ray lengths, which object gets
// which highlight, the dashboard placement and the mode indicator.
class VisualizationManager
{
public:
    void SetDashboardMode(DashboardMode mode) { dashboard_ = mode; }
    DashboardMode GetDashboardMode() const { return dashboard_; }
    // Wrist -> head-locked -> off -> wrist.
    DashboardMode CycleDashboard();

    VisualizationState Build(
        const std::array<ControllerMapper::HandWorld, 2> &hands,
        const std::array<InteractionManager::HandResult, 2> &pointing,
        const EntityId &selected, const std::array<EntityId, 2> &held,
        const std::string &mode) const;

private:
    DashboardMode dashboard_ = DashboardMode::Wrist;
};
}
