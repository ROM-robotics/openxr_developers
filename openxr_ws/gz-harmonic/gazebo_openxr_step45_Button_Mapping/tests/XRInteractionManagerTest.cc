#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include <X11/Xlib.h>
#include <gz/math/Pose3.hh>
#include <gz/rendering/Geometry.hh>
#include <gz/rendering/RenderEngine.hh>
#include <gz/rendering/RenderingIface.hh>
#include <gz/rendering/Scene.hh>
#include <gz/rendering/Visual.hh>

#include "XRControllerRenderer.hh"
#include "XRInteractionManager.hh"

#define REQUIRE(condition)                                                    \
    do                                                                        \
    {                                                                         \
        if (!(condition))                                                     \
        {                                                                     \
            std::cerr << "Failed at line " << __LINE__ << ": " #condition     \
                      << '\n';                                                \
            return false;                                                     \
        }                                                                     \
    } while (false)

namespace
{
gz::rendering::VisualPtr AddBox(const gz::rendering::ScenePtr &scene,
                                const gz::rendering::VisualPtr &parent,
                                const std::string &name,
                                const gz::math::Vector3d &position,
                                const gz::math::Vector3d &scale)
{
    auto visual = scene->CreateVisual(name);
    visual->AddGeometry(scene->CreateBox());
    visual->SetLocalPosition(position);
    visual->SetLocalScale(scale);
    parent->AddChild(visual);
    return visual;
}

XRControllerMapper::HandWorld Hand(const gz::math::Pose3d &aim, float trigger,
                                   float squeeze = 0.0f)
{
    XRControllerMapper::HandWorld hand;
    hand.gripVisible = hand.aimVisible = true;
    hand.grip = hand.aim = aim;
    hand.trigger = trigger;
    hand.squeeze = squeeze;
    return hand;
}

bool Run(const gz::rendering::ScenePtr &scene)
{
    // A model visual with a nested link visual, like the Gazebo GUI scene.
    auto model = scene->CreateVisual("target_box");
    scene->RootVisual()->AddChild(model);
    AddBox(scene, model, "target_box::link", {3.0, 0.0, 2.0}, {1.0, 1.0, 1.0});
    auto ground = scene->CreateVisual("ground_plane");
    scene->RootVisual()->AddChild(ground);
    AddBox(scene, ground, "ground_plane::link", {0.0, 0.0, -0.5}, {50.0, 50.0, 1.0});

    XRControllerRenderer controllers;
    XRInteractionManager manager;
    std::vector<float> pulses;
    manager.SetHapticSink([&](unsigned int, float amplitude, float)
                          { pulses.push_back(amplitude); });
    const gz::math::Pose3d forward(0, 0, 2.0, 0, 0, 0);
    const gz::math::Pose3d left(0, 0, 2.0, 0, 0, 1.5707963);
    const gz::math::Pose3d down(0, 0, 2.0, 0, 1.5707963, 0);

    // Mirrors XRCamera::UpdateControllers, except that the controller visuals
    // are deliberately left visible: the object ray must not depend on them
    // being hidden, since the ray shortens to the hit and ends at the object.
    std::array<double, 2> lengths{XRControllerRenderer::kRayLength,
                                  XRControllerRenderer::kRayLength};
    const auto cast = [&](const gz::math::Pose3d &aim, float trigger,
                          float squeeze = 0.0f)
    {
        const std::array<XRControllerMapper::HandWorld, 2> hands{
            Hand(aim, trigger, squeeze), Hand(aim, 0.0f)};
        // Bounding boxes (used by the highlights) update on a scene render.
        scene->PreRender();
        scene->PostRender();
        const auto results = manager.Update(scene, hands);
        for (unsigned int i = 0; i < 2; ++i)
        {
            lengths[i] = results[i].hitDistance > 0.0
                ? results[i].hitDistance : XRControllerRenderer::kRayLength;
        }
        controllers.Update(scene, hands, lengths);
        return results;
    };

    // The model is hit through its nested link visual, 2.5 m ahead (box face).
    auto result = cast(forward, 0.0f);
    std::cout << "[XRInteractionManagerTest] hover=" << result[0].hovered
              << " distance=" << result[0].hitDistance << std::endl;
    REQUIRE(result[0].hovered == "target_box");
    REQUIRE(std::abs(result[0].hitDistance - 2.5) < 0.05);
    REQUIRE(result[0].selected.empty());
    REQUIRE(result[1].hovered == "target_box");

    // The hover highlight surrounds the object, so it sits in front of it. It
    // must never block the ray: hovering stays stable frame after frame.
    for (int frame = 0; frame < 4; ++frame)
    {
        result = cast(forward, 0.0f);
        REQUIRE(result[0].hovered == "target_box");
        REQUIRE(std::abs(result[0].hitDistance - 2.5) < 0.05);
    }

    // Empty space and the ground plane are not selectable.
    result = cast(left, 0.0f);
    REQUIRE(result[0].hovered.empty() && result[0].hitDistance < 0.0);
    result = cast(down, 0.0f);
    REQUIRE(result[0].hovered.empty());

    // Trigger press while hovering selects; the selection survives aiming away.
    result = cast(forward, 1.0f);
    REQUIRE(result[0].selected == "target_box");
    REQUIRE(scene->VisualByName("xr_select_left_selected"));

    // The highlight box surrounds the object, so it sits in front of it. It
    // must never block the ray: hovering must stay stable frame after frame.
    for (int frame = 0; frame < 4; ++frame)
    {
        result = cast(forward, 0.0f);
        REQUIRE(result[0].hovered == "target_box");
        REQUIRE(result[0].selected == "target_box");
    }
    result = cast(left, 0.0f);
    REQUIRE(result[0].hovered.empty() && result[0].selected == "target_box");

    // Pressing on empty space clears it.
    result = cast(left, 1.0f);
    REQUIRE(result[0].selected.empty());

    // Grip grab: the model keeps its pose relative to the hand, so moving the
    // hand 1 m to +Y asks the server for the model at (0, 1, 0). The sink gets
    // nothing before the grab or after the release.
    std::vector<std::pair<std::string, gz::math::Pose3d>> sent;
    manager.SetPoseSink([&](const std::string &name, const gz::math::Pose3d &p)
                        { sent.emplace_back(name, p); });
    result = cast(forward, 0.0f, 0.0f);
    REQUIRE(sent.empty());
    result = cast(forward, 0.0f, 1.0f);
    REQUIRE(result[0].grabbed == "target_box");
    REQUIRE(sent.size() == 1 && sent.back().first == "target_box");
    REQUIRE(sent.back().second.Pos().Length() < 1e-6);
    const gz::math::Pose3d moved(0, 1.0, 2.0, 0, 0, 0);
    result = cast(moved, 0.0f, 1.0f);
    REQUIRE(result[0].grabbed == "target_box");
    REQUIRE(sent.size() == 2);
    REQUIRE((sent.back().second.Pos() - gz::math::Vector3d(0, 1.0, 0)).Length() < 1e-6);
    result = cast(moved, 0.0f, 0.0f);
    REQUIRE(result[0].grabbed.empty() && sent.size() == 2);
    result = cast(moved, 0.0f, 0.0f);
    REQUIRE(sent.size() == 2);

    controllers.Reset();
    manager.Reset();
    REQUIRE(!scene->VisualByName("xr_select_left_hover"));

    // Cues: hover (0.15), select (0.5), grab (0.9) and release (0.3).
    const auto has = [&](float amplitude)
    {
        return std::any_of(pulses.begin(), pulses.end(), [&](float a)
                           { return std::abs(a - amplitude) < 1e-6f; });
    };
    REQUIRE(has(0.15f) && has(0.5f) && has(0.9f) && has(0.3f));
    return true;
}
}

int main()
{
    Display *display = XOpenDisplay(nullptr);
    if (!display)
    {
        std::cerr << "An accessible X11 display is required" << std::endl;
        return 77;
    }
    XCloseDisplay(display);

    auto *engine = gz::rendering::engine("ogre2");
    if (!engine)
    {
        std::cerr << "Unable to load OGRE2" << std::endl;
        return 1;
    }
    auto scene = engine->CreateScene("interaction_test");
    if (!scene || !scene->IsInitialized() || !scene->RootVisual())
    {
        std::cerr << "Unable to create scene" << std::endl;
        return 1;
    }
    const bool success = Run(scene);
    engine->DestroyScene(scene);
    scene.reset();
    gz::rendering::unloadEngine("ogre2");
    if (!success)
        return 1;
    std::cout << "XRInteractionManager test passed" << std::endl;
    return 0;
}
