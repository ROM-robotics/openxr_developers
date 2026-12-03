#pragma once

#include <array>
#include <chrono>
#include <string>

#include <gz/math/Color.hh>
#include <gz/rendering/RenderTypes.hh>

#include "core/visualization/VisualizationState.hh"

namespace vr::gazebo
{
// Draws the core's VisualizationState in the Gazebo GUI scene: a controller
// body, aim ray and tip per hand, and wireframe highlight boxes (hover
// yellow, selected green by default, held cyan). Highlights are separate
// overlay visuals, so object materials are never changed. Every visual is
// named "xr_..." so ray queries skip it. Render thread only.
class GazeboVisualization
{
public:
    static constexpr float kTriggerPressed = 0.5f;

    // Named colours: green yellow cyan blue red white.
    static gz::math::Color NamedColor(const std::string &name);
    void SetSelectionColor(const gz::math::Color &color)
    {
        selectionColor_ = color;
    }

    void Update(const gz::rendering::ScenePtr &scene,
                const core::VisualizationState &state);
    // Hides the controller visuals so they cannot block an object ray query.
    void HideControllers();
    void Reset();
    bool Created() const { return created_; }

private:
    struct Hand
    {
        gz::rendering::VisualPtr body;
        gz::rendering::VisualPtr ray;
        gz::rendering::VisualPtr tip;
        gz::rendering::VisualPtr hoverBox;
        gz::rendering::MaterialPtr bodyMaterial;
        gz::rendering::MaterialPtr rayMaterial;
        gz::rendering::MaterialPtr pressedMaterial;
        bool wasTracked = false;
        bool pressed = false;
    };

    bool Create(const gz::rendering::ScenePtr &scene);
    void Highlight(const gz::rendering::VisualPtr &box,
                   const std::string &target) const;
    void LogState(const core::VisualizationState &state);

    gz::rendering::ScenePtr scene_;
    std::array<Hand, 2> hands_;
    gz::rendering::VisualPtr selectBox_;
    gz::rendering::VisualPtr grabBox_;
    gz::rendering::MaterialPtr hoverMaterial_;
    gz::rendering::MaterialPtr selectMaterial_;
    gz::rendering::MaterialPtr grabMaterial_;
    gz::math::Color selectionColor_{0.1f, 1.0f, 0.3f, 1.0f};
    bool created_ = false;
    std::chrono::steady_clock::time_point lastLog_{};
};
}
