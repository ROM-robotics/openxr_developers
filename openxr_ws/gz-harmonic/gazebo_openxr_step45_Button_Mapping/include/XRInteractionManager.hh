#pragma once

#include <array>
#include <functional>
#include <string>
#include <utility>

#include <gz/math/Pose3.hh>
#include <gz/math/Vector3.hh>
#include <gz/rendering/RenderTypes.hh>

#include "XRControllerMapper.hh"
#include "XRGrabLogic.hh"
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
        std::string grabbed;
    };

    // Receives the desired world pose of a grabbed model, once per update
    // while the grab is held. The plugin forwards it to the Gazebo server.
    using PoseSink =
        std::function<void(const std::string &, const gz::math::Pose3d &)>;
    void SetPoseSink(PoseSink sink) { poseSink_ = std::move(sink); }

    // Short vibration cue for a hand: (hand index, amplitude 0..1, seconds).
    using HapticSink = std::function<void(unsigned int, float, float)>;
    void SetHapticSink(HapticSink sink) { hapticSink_ = std::move(sink); }

    // Names of top-level visuals that can never be selected or hovered.
    static bool IsIgnored(const std::string &name);
    // Visuals created by this class and XRControllerRenderer ("xr_" prefix).
    static bool IsOwnVisual(const std::string &name);

    std::array<HandResult, 2> Update(
        const gz::rendering::ScenePtr &scene,
        const std::array<XRControllerMapper::HandWorld, 2> &hands);
    void Reset();

private:
    struct Hand
    {
        XRSelectionLogic logic;
        XRGrabLogic grab;
        gz::math::Pose3d grabOffset;
        bool grabValid = false;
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
    PoseSink poseSink_;
    HapticSink hapticSink_;
    void Pulse(unsigned int hand, float amplitude, float seconds)
    {
        if (hapticSink_)
            hapticSink_(hand, amplitude, seconds);
    }
    gz::rendering::MaterialPtr hoverMaterial_;
    gz::rendering::MaterialPtr selectMaterial_;
};
