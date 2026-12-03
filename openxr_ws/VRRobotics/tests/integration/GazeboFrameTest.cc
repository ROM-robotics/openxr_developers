#include <cmath>
#include <iostream>

#include <gz/rendering/Camera.hh>
#include <gz/rendering/Geometry.hh>
#include <gz/rendering/Image.hh>
#include <gz/rendering/RenderEngine.hh>
#include <gz/rendering/RenderingIface.hh>
#include <gz/rendering/Scene.hh>
#include <gz/rendering/Visual.hh>

#include "core/CoreEngine.hh"
#include "core/tracking/CoordinateTransformer.hh"
#include "graphics/opengl/OpenGLBackend.hh"
#include "simulators/gazebo_harmonic/gui/GazeboCamera.hh"
#include "simulators/gazebo_harmonic/gui/GazeboDriver.hh"
#include "simulators/gazebo_harmonic/gui/GazeboScene.hh"

// Last: Xlib defines macros (Status, None) that break protobuf headers.
#include <X11/Xlib.h>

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

using namespace vr;
using L = core::LogicalInput;

namespace
{
struct Pixel
{
    int r = 0, g = 0, b = 0;
};

bool CenterPixel(const gz::rendering::CameraPtr &camera, Pixel &pixel)
{
    auto image = camera->CreateImage();
    camera->Copy(image);
    if (!image.Data() || image.Depth() != 3)
        return false;
    const auto *data = image.Data<unsigned char>();
    const auto offset =
        (image.Width() * (image.Height() / 2) + image.Width() / 2) * 3;
    pixel = {data[offset], data[offset + 1], data[offset + 2]};
    return true;
}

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

// Eyes at the tracking origin looking forward: tracking space lands on the
// world anchor (0, 0, 2).
std::array<core::EyeView, 2> Eyes(const gz::math::Pose3d &pose = {})
{
    std::array<core::EyeView, 2> eyes;
    for (auto &eye : eyes)
    {
        eye.pose = pose;
        eye.fov = {-0.5, 0.5, 0.5, -0.5};
    }
    return eyes;
}

struct Frame
{
    gazebo::GazeboDriver &sim;
    gazebo::GazeboCamera &camera;
    core::CoreEngine &core;
    double now = 10.0;

    core::CoreFrameResult Run(const core::InputFrame &input,
                              const std::array<core::EyeView, 2> &eyes = Eyes())
    {
        sim.BeginFrame();
        auto result = core.Update(sim, input, eyes, now);
        now += 0.011;
        sim.UpdateVisuals(result.visuals);
        camera.RenderTrackedViews(result.eyeWorld, {eyes[0].fov, eyes[1].fov});
        return result;
    }
};

bool Controllers(const gz::rendering::ScenePtr &scene)
{
    scene->SetBackgroundColor(0.0, 0.0, 0.0);
    gazebo::GazeboScene gzScene;
    graphics::OpenGLBackend graphics;
    gazebo::GazeboDriver sim(gzScene, nullptr);
    gazebo::GazeboCamera camera(gzScene, graphics);
    core::CoreEngine core;

    REQUIRE(camera.FindScene() && camera.CreateStereoCameras());
    auto left = std::dynamic_pointer_cast<gz::rendering::Camera>(
        scene->SensorByName("xr_left_eye"));
    REQUIRE(left);
    left->SetImageFormat(gz::rendering::PF_R8G8B8);
    std::dynamic_pointer_cast<gz::rendering::Camera>(
        scene->SensorByName("xr_right_eye"))->SetImageFormat(gz::rendering::PF_R8G8B8);
    scene->SetCameraPassCountPerGpuFlush(1);
    REQUIRE(camera.RenderStereoDiagnostic() && camera.ValidateStereoTextures());
    REQUIRE(!core.TrackingToWorld());

    // Left controller 1 m in front of the head (OpenXR (0, 0, -1)).
    core::InputFrame tracked;
    auto &hand = tracked.hands[0];
    hand.gripValid = hand.aimValid = true;
    hand.grip = hand.aim =
        core::CoordinateTransformer::PoseFromOpenXR(0, 0, -1, 1, 0, 0, 0);
    tracked.Set(L::TriggerRight, 1.0f);

    Frame frame{sim, camera, core};
    Pixel pixel;
    frame.Run(tracked);
    REQUIRE(core.TrackingToWorld());
    REQUIRE(CenterPixel(left, pixel));
    std::cout << "[GazeboFrameTest] visible pixel rgb=" << pixel.r << ','
              << pixel.g << ',' << pixel.b << std::endl;
    REQUIRE(pixel.b > 128 && pixel.b > pixel.r + 100);

    auto body = scene->VisualByName("xr_controller_left_body");
    auto ray = scene->VisualByName("xr_controller_left_ray");
    auto tip = scene->VisualByName("xr_controller_left_tip");
    REQUIRE(body && ray && tip);
    // Anchor (0,0,2) + OpenXR (0,0,-1) -> Gazebo (1,0,2).
    REQUIRE((body->WorldPose().Pos() - gz::math::Vector3d(1.03, 0, 2)).Length() < 1e-6);
    REQUIRE((ray->WorldPose().Pos() - gz::math::Vector3d(2.0, 0, 2)).Length() < 1e-6);
    REQUIRE((tip->WorldPose().Pos() - gz::math::Vector3d(3.0, 0, 2)).Length() < 1e-6);

    // Tracking loss hides the controller.
    frame.Run(core::InputFrame{});
    REQUIRE(CenterPixel(left, pixel));
    REQUIRE(pixel.r < 30 && pixel.g < 30 && pixel.b < 30);

    // Regained shows it again; HideControllers() hides it.
    frame.Run(tracked);
    REQUIRE(CenterPixel(left, pixel));
    REQUIRE(pixel.b > 128);
    sim.UpdateVisuals(core.HideControllers(sim, frame.now).visuals);
    const auto eyes = Eyes();
    REQUIRE(camera.RenderTrackedViews(
        {*core.TrackingToWorld() * eyes[0].pose, *core.TrackingToWorld() * eyes[1].pose},
        {eyes[0].fov, eyes[1].fov}));
    REQUIRE(CenterPixel(left, pixel));
    REQUIRE(pixel.r < 30 && pixel.g < 30 && pixel.b < 30);

    left.reset();
    body.reset();
    ray.reset();
    tip.reset();
    camera.Reset();
    sim.Reset();
    REQUIRE(!scene->VisualByName("xr_controller_left_body"));
    REQUIRE(!scene->SensorByName("xr_left_eye"));
    return true;
}

bool Interaction(const gz::rendering::ScenePtr &scene)
{
    // A model visual with a nested link visual, like the Gazebo GUI scene.
    auto model = scene->CreateVisual("target_box");
    scene->RootVisual()->AddChild(model);
    AddBox(scene, model, "target_box::link", {3.0, 0.0, 2.0}, {1.0, 1.0, 1.0});
    auto ground = scene->CreateVisual("ground_plane");
    scene->RootVisual()->AddChild(ground);
    AddBox(scene, ground, "ground_plane::link", {0.0, 0.0, -0.5}, {50.0, 50.0, 1.0});

    gazebo::GazeboScene gzScene;
    REQUIRE(gzScene.Find());
    gazebo::GazeboDriver sim(gzScene, nullptr);
    core::CoreEngine core;
    double now = 20.0;

    const auto cast = [&](const gz::math::Pose3d &aim, float select,
                          float grip = 0.0f)
    {
        core::InputFrame input;
        for (auto &hand : input.hands)
        {
            hand.gripValid = hand.aimValid = true;
            hand.grip = hand.aim = aim;
        }
        input.Set(L::TriggerRight, select);
        input.Set(L::GripRight, grip);
        // Bounding boxes (used by the highlights) update on a scene render.
        scene->PreRender();
        scene->PostRender();
        sim.BeginFrame();
        auto result = core.Update(sim, input, Eyes(), now);
        now += 0.011;
        sim.UpdateVisuals(result.visuals);
        return result;
    };
    const gz::math::Pose3d forward;
    const gz::math::Pose3d left(0, 0, 0, 0, 0, 1.5707963);
    const gz::math::Pose3d down(0, 0, 0, 0, 1.5707963, 0);

    // The model is hit through its nested link visual, 2.5 m ahead. The
    // hover box sits in front of the object but never blocks the ray.
    for (int frame = 0; frame < 5; ++frame)
    {
        const auto r = cast(forward, 0.0f);
        REQUIRE(r.visuals.hover[1] == "target_box");
        REQUIRE(std::abs(r.visuals.rayLengths[1] - 2.5) < 0.05);
    }
    REQUIRE(scene->VisualByName("xr_select_right_hover"));

    // Empty space and the ground plane are not hovered.
    REQUIRE(cast(left, 0.0f).visuals.hover[1].empty());
    REQUIRE(cast(down, 0.0f).visuals.hover[1].empty());

    // Select (right trigger): the green box replaces the hover box.
    auto r = cast(forward, 1.0f);
    REQUIRE(r.visuals.selected == "target_box");
    r = cast(forward, 0.0f);
    REQUIRE(scene->VisualByName("xr_select_selected"));
    REQUIRE(r.visuals.hover[1].empty());

    // Grab (right grip): held highlight, entity pose from the GUI scene.
    r = cast(forward, 0.0f, 1.0f);
    REQUIRE(r.visuals.grabbed == "target_box" && core.Grasping().Holding(1));
    REQUIRE(scene->VisualByName("xr_select_grabbed"));
    REQUIRE(r.visuals.selected.empty());
    r = cast(forward, 0.0f, 0.0f);
    REQUIRE(!core.Grasping().HoldingAny());

    // The ray reaches only as far as the configured distance.
    // (target_box is selected, so the ray length shows the hit.)
    core.Interaction().SetMaxRayDistance(2.0);
    REQUIRE(cast(forward, 0.0f).visuals.rayLengths[1] ==
            core::VisualizationState::kRayLength);
    core.Interaction().SetMaxRayDistance(10.0);
    REQUIRE(std::abs(cast(forward, 0.0f).visuals.rayLengths[1] - 2.5) < 0.05);

    // Regression: a small object on a large table, aimed at from above.
    // Ogre2's RayQuery measured distances in scaled mesh units, so the table
    // (scale >= 1) always beat the 0.15 m box on it and nothing could be
    // picked. gz-sim tags model visuals; an untagged GUI helper around the
    // hand must not block the ray.
    auto table = scene->CreateVisual("table");
    scene->RootVisual()->AddChild(table);
    AddBox(scene, table, "table::link", {1.2, 3.0, 0.6}, {1.0, 2.0, 1.2});
    auto small = scene->CreateVisual("small_box");
    scene->RootVisual()->AddChild(small);
    AddBox(scene, small, "small_box::link", {1.0, 3.0, 1.28}, {0.15, 0.15, 0.15});
    auto helper = scene->CreateVisual("gui_helper");
    scene->RootVisual()->AddChild(helper);
    AddBox(scene, helper, "gui_helper::box", {0.3, 2.8, 1.5}, {0.5, 0.5, 0.5});
    for (const auto &name : {"target_box", "ground_plane", "table", "small_box"})
        scene->VisualByName(name)->SetUserData("gazebo-entity", 1);

    const gz::math::Vector3d hand(0.3, 2.8, 1.5);
    const gz::math::Vector3d boxCentre(1.0, 3.0, 1.28);
    gz::math::Quaterniond towards;
    towards.SetFrom2Axes(gz::math::Vector3d::UnitX, (boxCentre - hand).Normalized());
    // Tracking space = world - anchor (0, 0, 2) for eyes at the origin.
    const gz::math::Pose3d fromAbove(hand - gz::math::Vector3d(0, 0, 2), towards);
    r = cast(fromAbove, 0.0f);
    std::cout << "[GazeboFrameTest] from above: hover=" << r.visuals.hover[1]
              << " ray=" << r.visuals.rayLengths[1] << std::endl;
    REQUIRE(r.visuals.hover[1] == "small_box");
    // Entry through the box's near face, just short of its centre.
    const double centre = (boxCentre - hand).Length();
    REQUIRE(r.visuals.rayLengths[1] > centre - 0.15 &&
            r.visuals.rayLengths[1] < centre);

    sim.Reset();
    REQUIRE(!scene->VisualByName("xr_select_right_hover"));
    REQUIRE(!scene->VisualByName("xr_controller_right_ray"));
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
    auto scene = engine->CreateScene("gazebo_frame_test");
    if (!scene || !scene->IsInitialized() || !scene->RootVisual())
    {
        std::cerr << "Unable to create scene" << std::endl;
        return 1;
    }
    const bool success = Controllers(scene) && Interaction(scene);
    engine->DestroyScene(scene);
    scene.reset();
    gz::rendering::unloadEngine("ogre2");
    if (!success)
        return 1;
    std::cout << "Gazebo frame test passed" << std::endl;
    return 0;
}
