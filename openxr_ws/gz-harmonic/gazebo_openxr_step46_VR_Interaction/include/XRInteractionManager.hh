#pragma once

#include <array>
#include <chrono>
#include <functional>
#include <string>
#include <utility>

#include <gz/math/Pose3.hh>
#include <gz/math/Vector3.hh>
#include <gz/rendering/RenderTypes.hh>

#include "XRControllerMapper.hh"
#include "XRGrabLogic.hh"
#include "XRInteractionState.hh"
#include "XRObjectGrab.hh"
#include "XRRaycast.hh"
#include "XRSelectionLogic.hh"

// Object interaction in the Gazebo GUI scene. It ties together:
//   XRRaycast           aim ray -> model visual
//   XRSelectionLogic    trigger -> one shared selection
//   XRGrabLogic         grip -> grab begin / end per hand
//   XRObjectGrab        which hand holds which model (and the offset)
//   XRInteractionState  Idle / Hovering / Selected / Grabbed / ...
// and draws wireframe highlights: hover yellow, selected green, held cyan.
// Highlights are separate overlay visuals, so the object's own material is
// never changed. Must be called from the render thread that owns the scene.
//
// Flow: point at an object, press the Select trigger, hold a Grab grip.
// Only the selected object can be grabbed, and by one hand at a time.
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

    // Wanted world pose of a held model, once per update while it is held.
    using PoseSink =
        std::function<void(const std::string &, const gz::math::Pose3d &)>;
    void SetPoseSink(PoseSink sink) { poseSink_ = std::move(sink); }

    // A held model was let go with the controller still tracked.
    using ReleaseSink = std::function<void(const std::string &)>;
    void SetReleaseSink(ReleaseSink sink) { releaseSink_ = std::move(sink); }

    // Whether a model may be selected and grabbed. A model that fails still
    // blocks the ray. Without a filter every model is eligible.
    using EligibleFilter = std::function<bool(const std::string &)>;
    void SetEligibleFilter(EligibleFilter filter)
    {
        eligible_ = std::move(filter);
    }

    // Short vibration cue for a hand: (hand index, amplitude 0..1, seconds).
    using HapticSink = std::function<void(unsigned int, float, float)>;
    void SetHapticSink(HapticSink sink) { hapticSink_ = std::move(sink); }

    void SetMaxRayDistance(double metres) { raycast_.SetMaxDistance(metres); }
    double MaxRayDistance() const { return raycast_.MaxDistance(); }

    XRInteractionState::State State() const { return state_.Get(); }
    const std::string &Selected() const { return selected_; }

    std::array<HandResult, 2> Update(
        const gz::rendering::ScenePtr &scene,
        const std::array<XRControllerMapper::HandWorld, 2> &hands);
    void Reset();

private:
    struct Hand
    {
        XRSelectionLogic logic;
        XRGrabLogic grab;
        gz::rendering::VisualPtr hoverBox;
        std::string lastHover;
    };

    bool Create(const gz::rendering::ScenePtr &scene);
    void Highlight(const gz::rendering::VisualPtr &box,
                   const gz::rendering::VisualPtr &target);
    void Pulse(unsigned int hand, float amplitude, float seconds)
    {
        if (hapticSink_)
            hapticSink_(hand, amplitude, seconds);
    }

    gz::rendering::ScenePtr scene_;
    XRRaycast raycast_;
    XRObjectGrab objectGrab_;
    XRInteractionState state_;
    std::array<Hand, 2> hands_;
    std::string selected_;
    PoseSink poseSink_;
    ReleaseSink releaseSink_;
    EligibleFilter eligible_;
    HapticSink hapticSink_;
    gz::rendering::VisualPtr selectBox_;
    gz::rendering::VisualPtr grabBox_;
    gz::rendering::MaterialPtr hoverMaterial_;
    gz::rendering::MaterialPtr selectMaterial_;
    gz::rendering::MaterialPtr grabMaterial_;
    std::chrono::steady_clock::time_point lastUpdate_{};
};
