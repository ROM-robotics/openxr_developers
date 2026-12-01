#include <cmath>
#include <iostream>

#include <X11/Xlib.h>
#include <gz/rendering/Camera.hh>
#include <gz/rendering/Image.hh>
#include <gz/rendering/RenderEngine.hh>
#include <gz/rendering/RenderingIface.hh>
#include <gz/rendering/Scene.hh>
#include <gz/rendering/Visual.hh>

#include "XRCamera.hh"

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

XrView View()
{
    XrView view{XR_TYPE_VIEW};
    view.pose.orientation.w = 1.0f;
    view.fov = {-0.5f, 0.5f, 0.5f, -0.5f};
    return view;
}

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

bool Run(const gz::rendering::ScenePtr &scene)
{
    scene->SetBackgroundColor(0.0, 0.0, 0.0);

    XRCamera cameras;
    REQUIRE(cameras.FindScene() && cameras.CreateStereoCameras());
    auto left = std::dynamic_pointer_cast<gz::rendering::Camera>(
        scene->SensorByName("xr_left_eye"));
    auto right = std::dynamic_pointer_cast<gz::rendering::Camera>(
        scene->SensorByName("xr_right_eye"));
    REQUIRE(left && right);
    left->SetImageFormat(gz::rendering::PF_R8G8B8);
    right->SetImageFormat(gz::rendering::PF_R8G8B8);
    scene->SetCameraPassCountPerGpuFlush(1);
    REQUIRE(cameras.RenderStereoDiagnostic() && cameras.ValidateStereoTextures());
    REQUIRE(!cameras.TrackingToWorld());

    XRInput::HandState leftHand;
    leftHand.gripValid = leftHand.aimValid = true;
    leftHand.gripPose.orientation.w = 1.0f;
    leftHand.gripPose.position = {0.0f, 0.0f, -1.0f};
    leftHand.aimPose = leftHand.gripPose;
    leftHand.triggerActive = true;
    leftHand.trigger = 1.0f;
    const XRInput::HandState rightHand;

    const auto view = View();
    Pixel pixel;

    // Controller 1 m in front of the head must appear at the image centre
    // in the left-hand colour (blue).
    cameras.SetControllerStates(leftHand, rightHand);
    REQUIRE(cameras.UpdateTrackedViews(view, view));
    REQUIRE(cameras.TrackingToWorld());
    REQUIRE(CenterPixel(left, pixel));
    std::cout << "[XRControllerRendererTest] visible pixel rgb=" << pixel.r
              << ',' << pixel.g << ',' << pixel.b << std::endl;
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
    cameras.SetControllerStates(XRInput::HandState{}, rightHand);
    REQUIRE(cameras.UpdateTrackedViews(view, view));
    REQUIRE(CenterPixel(left, pixel));
    REQUIRE(pixel.r < 30 && pixel.g < 30 && pixel.b < 30);

    // Tracking regained shows it again, and HideControllers() hides it.
    cameras.SetControllerStates(leftHand, rightHand);
    REQUIRE(cameras.UpdateTrackedViews(view, view));
    REQUIRE(CenterPixel(left, pixel));
    REQUIRE(pixel.b > 128);
    cameras.HideControllers();
    REQUIRE(cameras.UpdateTrackedViews(view, view));
    REQUIRE(CenterPixel(left, pixel));
    REQUIRE(pixel.r < 30 && pixel.g < 30 && pixel.b < 30);

    // A recenter taken while the head is rolled upside down must keep the
    // world upright: only yaw may enter the tracking alignment.
    XrView rolled = View();
    rolled.pose.orientation = {0.0f, 0.0f, 1.0f, 0.0f};
    cameras.RequestRecenter();
    REQUIRE(cameras.UpdateTrackedViews(rolled, rolled));
    const auto trackingToWorld = cameras.TrackingToWorld();
    REQUIRE(trackingToWorld);
    REQUIRE((trackingToWorld->Rot().RotateVector(gz::math::Vector3d::UnitZ) -
             gz::math::Vector3d::UnitZ).Length() < 1e-6);

    left.reset();
    right.reset();
    body.reset();
    ray.reset();
    tip.reset();
    cameras.Reset();
    REQUIRE(!scene->VisualByName("xr_controller_left_body"));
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
    auto scene = engine->CreateScene("controller_renderer_test");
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
    std::cout << "XRControllerRenderer test passed" << std::endl;
    return 0;
}
