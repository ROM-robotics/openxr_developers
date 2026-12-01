#pragma once

#include <array>
#include <string>

#include <gz/math/Vector3.hh>
#include <gz/rendering/RenderTypes.hh>

#include "XRControllerMapper.hh"
#include "XRSelectionLogic.hh"

// Casts each controller's aim ray into the Gazebo GUI scene, tracks the
// hovered and selected object per hand and draws wireframe highlights.
// Must be called from the render thread that owns the scene.
class XRInteractionManager
{
public:
    struct HandResult
    {
        std::string hovered;
        double hitDistance = -1.0;
        std::string selected;
    };

    // Names of top-level visuals that can never be selected or hovered.
    static bool IsIgnored(const std::string &name);

    std::array<HandResult, 2> Update(
        const gz::rendering::ScenePtr &scene,
        const std::array<XRControllerMapper::HandWorld, 2> &hands);
    void Reset();

private:
    struct Hand
    {
        XRSelectionLogic logic;
        gz::rendering::VisualPtr hoverBox;
        gz::rendering::VisualPtr selectBox;
        std::string lastHover;
    };

    bool Create(const gz::rendering::ScenePtr &scene);
    // Returns the top-level (model) visual hit by the ray, if any.
    gz::rendering::VisualPtr Cast(const gz::math::Pose3d &aim, double &distance);
    void Highlight(const gz::rendering::VisualPtr &box,
                   const gz::rendering::VisualPtr &target);

    gz::rendering::ScenePtr scene_;
    gz::rendering::RayQueryPtr ray_;
    std::array<Hand, 2> hands_;
    gz::rendering::MaterialPtr hoverMaterial_;
    gz::rendering::MaterialPtr selectMaterial_;
};
