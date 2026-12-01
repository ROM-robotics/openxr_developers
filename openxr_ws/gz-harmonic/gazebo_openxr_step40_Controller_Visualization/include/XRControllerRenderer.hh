#pragma once

#include <array>
#include <chrono>

#include <gz/rendering/RenderTypes.hh>

#include "XRControllerMapper.hh"

// Draws a virtual controller and an aim ray per hand in the Gazebo scene.
// Must be called from the render thread that owns the scene.
class XRControllerRenderer
{
public:
    static constexpr double kRayLength = 2.0;
    static constexpr float kTriggerPressed = 0.5f;

    void Update(const gz::rendering::ScenePtr &scene,
                const std::array<XRControllerMapper::HandWorld, 2> &hands);
    void Reset();
    bool Created() const { return created_; }

private:
    struct Hand
    {
        gz::rendering::VisualPtr body;
        gz::rendering::VisualPtr ray;
        gz::rendering::VisualPtr tip;
        gz::rendering::MaterialPtr bodyMaterial;
        gz::rendering::MaterialPtr rayMaterial;
        gz::rendering::MaterialPtr pressedMaterial;
        bool wasTracked = false;
        bool pressed = false;
    };

    bool Create(const gz::rendering::ScenePtr &scene);
    void LogState(const std::array<XRControllerMapper::HandWorld, 2> &hands);

    gz::rendering::ScenePtr scene_;
    std::array<Hand, 2> hands_;
    bool created_ = false;
    std::chrono::steady_clock::time_point lastLog_{};
};
