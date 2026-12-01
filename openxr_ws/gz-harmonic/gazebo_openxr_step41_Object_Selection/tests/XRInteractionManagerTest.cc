#include <iostream>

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

XRControllerMapper::HandWorld Hand(const gz::math::Pose3d &aim, float trigger)
{
    XRControllerMapper::HandWorld hand;
    hand.gripVisible = hand.aimVisible = true;
    hand.grip = hand.aim = aim;
    hand.trigger = trigger;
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
    const gz::math::Pose3d forward(0, 0, 2.0, 0, 0, 0);
    const gz::math::Pose3d left(0, 0, 2.0, 0, 0, 1.5707963);
    const gz::math::Pose3d down(0, 0, 2.0, 0, 1.5707963, 0);

    const auto cast = [&](const gz::math::Pose3d &aim, float trigger)
    {
        const std::array<XRControllerMapper::HandWorld, 2> hands{
            Hand(aim, trigger), Hand(aim, 0.0f)};
        // Controller visuals sit on the ray, so they must be hidden first.
        controllers.Update(scene, hands);
        controllers.HideAll();
        return manager.Update(scene, hands);
    };

    // The model is hit through its nested link visual, 2.5 m ahead (box face).
    auto result = cast(forward, 0.0f);
    std::cout << "[XRInteractionManagerTest] hover=" << result[0].hovered
              << " distance=" << result[0].hitDistance << std::endl;
    REQUIRE(result[0].hovered == "target_box");
    REQUIRE(std::abs(result[0].hitDistance - 2.5) < 0.05);
    REQUIRE(result[0].selected.empty());
    REQUIRE(result[1].hovered == "target_box");

    // Empty space and the ground plane are not selectable.
    result = cast(left, 0.0f);
    REQUIRE(result[0].hovered.empty() && result[0].hitDistance < 0.0);
    result = cast(down, 0.0f);
    REQUIRE(result[0].hovered.empty());

    // Trigger press while hovering selects; the selection survives aiming away.
    result = cast(forward, 1.0f);
    REQUIRE(result[0].selected == "target_box");
    REQUIRE(scene->VisualByName("xr_select_left_selected"));
    result = cast(left, 0.0f);
    REQUIRE(result[0].hovered.empty() && result[0].selected == "target_box");

    // Pressing on empty space clears it.
    result = cast(left, 1.0f);
    REQUIRE(result[0].selected.empty());

    controllers.Reset();
    manager.Reset();
    REQUIRE(!scene->VisualByName("xr_select_left_hover"));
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
