#include "simulators/gazebo_harmonic/gui/GazeboCamera.hh"

#include <cmath>
#include <fstream>
#include <iostream>

#include <gz/math/Matrix4.hh>
#include <gz/rendering/Camera.hh>
#include <gz/rendering/Image.hh>
#include <gz/rendering/Scene.hh>
#include <gz/rendering/Visual.hh>

#include "core/tracking/WorldAnchor.hh"

namespace vr::gazebo
{
namespace
{
void DumpEyeImage(const gz::rendering::CameraPtr &eye, const std::string &path)
{
    auto image = eye->CreateImage();
    eye->Copy(image);
    if (!image.Data() || image.Depth() != 3)
        return;
    std::ofstream out(path, std::ios::binary);
    out << "P6\n" << image.Width() << ' ' << image.Height() << "\n255\n";
    out.write(image.Data<char>(), image.MemorySize());
    std::cout << "[XRCamera] Dumped eye image " << path << std::endl;
}

bool SetProjection(const gz::rendering::CameraPtr &eye, const core::Fov &fov)
{
    const double left = std::tan(fov.angleLeft);
    const double right = std::tan(fov.angleRight);
    const double down = std::tan(fov.angleDown);
    const double up = std::tan(fov.angleUp);
    if (!(right > left && up > down))
        return false;
    constexpr double nearClip = 0.05;
    constexpr double farClip = 1000.0;
    const double invW = 1.0 / (right - left);
    const double invH = 1.0 / (up - down);
    gz::math::Matrix4d projection;
    projection.Set(2.0 * invW, 0, (right + left) * invW, 0,
                   0, 2.0 * invH, (up + down) * invH, 0,
                   0, 0, -(farClip + nearClip) / (farClip - nearClip),
                   -2.0 * farClip * nearClip / (farClip - nearClip),
                   0, 0, -1, 0);
    eye->SetProjectionMatrix(projection);
    return true;
}
}

GazeboCamera::GazeboCamera(GazeboScene &scene, IGraphicsBackend &graphics)
    : scene_(scene), graphics_(graphics)
{
}

bool GazeboCamera::FindScene()
{
    if (!scene_.Find())
    {
        if (cameraScene_)
            Reset();
        return false;
    }
    if (cameraScene_ && cameraScene_ != scene_.Get())
        Reset();
    return true;
}

bool GazeboCamera::CreateStereoCameras()
{
    if (!scene_.Ready())
    {
        std::cerr << "[XRCamera] Scene is not ready" << std::endl;
        return false;
    }
    if (leftEye_ && rightEye_)
        return true;
    const auto &scene = scene_.Get();
    const auto createEye = [&](const std::string &name, uint32_t width,
                               uint32_t height)
    {
        auto camera = scene->CreateCamera(name);
        if (camera)
        {
            camera->SetImageWidth(width);
            camera->SetImageHeight(height);
            camera->SetAspectRatio(static_cast<double>(width) / height);
            camera->SetNearClipPlane(0.05);
            camera->SetFarClipPlane(1000.0);
            // Far geometry shimmers without MSAA at VR pixel densities.
            camera->SetAntiAliasing(msaa_);
            scene->RootVisual()->AddChild(camera);
            camera->SetWorldPose(core::WorldAnchor::kDefault);
        }
        return camera;
    };
    cameraScene_ = scene;
    leftEye_ = createEye("xr_left_eye", leftWidth_, leftHeight_);
    rightEye_ = createEye("xr_right_eye", rightWidth_, rightHeight_);
    if (!leftEye_ || !rightEye_)
    {
        std::cerr << "[XRCamera] Stereo camera creation failed" << std::endl;
        Reset();
        return false;
    }
    std::cout << "[XRCamera] Stereo Cameras Created\n"
              << "Left: " << leftEye_->Name() << "\nRight: " << rightEye_->Name()
              << "\nResolution: " << leftWidth_ << " x " << leftHeight_
              << " left, " << rightWidth_ << " x " << rightHeight_
              << " right\nEye poses: runtime supplied" << std::endl;
    return true;
}

bool GazeboCamera::ConfigureEyeResolution(uint32_t leftWidth,
                                          uint32_t leftHeight,
                                          uint32_t rightWidth,
                                          uint32_t rightHeight)
{
    if (!leftWidth || !leftHeight || !rightWidth || !rightHeight)
        return false;
    if (leftWidth_ == leftWidth && leftHeight_ == leftHeight &&
        rightWidth_ == rightWidth && rightHeight_ == rightHeight)
        return true;
    leftWidth_ = leftWidth;
    leftHeight_ = leftHeight;
    rightWidth_ = rightWidth;
    rightHeight_ = rightHeight;
    if (!leftEye_ || !rightEye_)
        return true;
    leftEye_->SetImageWidth(leftWidth_);
    leftEye_->SetImageHeight(leftHeight_);
    leftEye_->SetAspectRatio(static_cast<double>(leftWidth_) / leftHeight_);
    rightEye_->SetImageWidth(rightWidth_);
    rightEye_->SetImageHeight(rightHeight_);
    rightEye_->SetAspectRatio(static_cast<double>(rightWidth_) / rightHeight_);
    textureValidationAttempted_ = false;
    textureValidationReady_ = false;
    std::cout << "[XRCamera] Runtime eye resolution: " << leftWidth_ << "x"
              << leftHeight_ << " / " << rightWidth_ << "x" << rightHeight_
              << std::endl;
    return true;
}

void GazeboCamera::RenderEyes()
{
    const auto &scene = scene_.Get();
    scene->PreRender();
    leftEye_->Render();
    rightEye_->Render();
    leftEye_->PostRender();
    rightEye_->PostRender();
    scene->PostRender();
}

bool GazeboCamera::CheckTextures(const char *what)
{
    const uint32_t left = leftEye_->RenderTextureGLId();
    const uint32_t right = rightEye_->RenderTextureGLId();
    if (!left || !right || left == right)
    {
        textureValidationReady_ = false;
        std::cerr << "[XRCamera] Invalid " << what << " stereo textures"
                  << std::endl;
        return false;
    }
    if (left != leftTextureId_ || right != rightTextureId_ ||
        !textureValidationAttempted_)
    {
        leftTextureId_ = left;
        rightTextureId_ = right;
        textureValidationAttempted_ = false;
        textureValidationReady_ = false;
        if (!ValidateStereoTextures())
        {
            std::cerr << "[XRCamera] " << what
                      << " stereo texture validation failed" << std::endl;
            return false;
        }
    }
    return true;
}

bool GazeboCamera::RenderStereoDiagnostic()
{
    if (stereoRenderReady_)
        return true;
    if (stereoRenderAttempted_)
        return false;
    if (!scene_.Ready() || !leftEye_ || !rightEye_)
    {
        std::cerr << "[XRCamera] Scene or stereo cameras are not ready"
                  << std::endl;
        return false;
    }
    stereoRenderAttempted_ = true;
    std::cout << "[XRCamera] Starting coordinated stereo render" << std::endl;
    RenderEyes();
    leftTextureId_ = leftEye_->RenderTextureGLId();
    rightTextureId_ = rightEye_->RenderTextureGLId();
    std::cout << "[XRCamera] Left texture ID: " << leftTextureId_
              << "\n[XRCamera] Right texture ID: " << rightTextureId_
              << std::endl;
    if (!leftTextureId_ || !rightTextureId_ || leftTextureId_ == rightTextureId_)
    {
        std::cerr << "[XRCamera] Invalid stereo render textures" << std::endl;
        return false;
    }
    stereoRenderReady_ = true;
    std::cout << "[XRCamera] Coordinated Stereo Render SUCCESS" << std::endl;
    return true;
}

bool GazeboCamera::UpdateStereoFrame()
{
    if (!stereoRenderReady_ || !scene_.Ready() || !leftEye_ || !rightEye_)
    {
        std::cerr << "[XRCamera] Stereo frame update is not ready" << std::endl;
        return false;
    }
    RenderEyes();
    if (!CheckTextures("updated"))
        return false;
    ++stereoFrameCount_;
    if (stereoFrameCount_ % 60 == 0)
        std::cout << "[XRCamera] Continuous Stereo Frame: " << stereoFrameCount_
                  << " | Left: " << leftTextureId_
                  << " | Right: " << rightTextureId_ << std::endl;
    return true;
}

bool GazeboCamera::RenderTrackedViews(
    const std::array<gz::math::Pose3d, 2> &eyeWorld,
    const std::array<core::Fov, 2> &fov)
{
    if (!stereoRenderReady_ || !scene_.Ready() || !leftEye_ || !rightEye_)
        return false;
    leftEye_->SetWorldPose(eyeWorld[0]);
    rightEye_->SetWorldPose(eyeWorld[1]);
    if (!SetProjection(leftEye_, fov[0]) || !SetProjection(rightEye_, fov[1]))
    {
        std::cerr << "[XRCamera] Invalid runtime per-eye FOV" << std::endl;
        return false;
    }
    RenderEyes();
    if (!CheckTextures("tracked"))
        return false;
    if (!dumpDir_.empty() && stereoFrameCount_ == 300)
    {
        DumpEyeImage(leftEye_, dumpDir_ + "/left_eye.ppm");
        DumpEyeImage(rightEye_, dumpDir_ + "/right_eye.ppm");
    }
    ++stereoFrameCount_;
    return true;
}

bool GazeboCamera::ValidateStereoTextures()
{
    if (!stereoRenderReady_ || !leftEye_ || !rightEye_)
    {
        std::cerr << "[XRCamera] Stereo textures are not ready" << std::endl;
        return false;
    }
    if (!textureValidationAttempted_)
    {
        textureValidationAttempted_ = true;
        textureValidationReady_ =
            graphics_.ValidateStereoTextures(leftTextureId_, rightTextureId_);
    }
    return textureValidationReady_;
}

bool GazeboCamera::TestFramebufferBlit()
{
    if (!textureValidationReady_ || !leftEye_)
    {
        std::cerr << "[XRCamera] Stereo texture validation is not ready"
                  << std::endl;
        return false;
    }
    if (!blitTestAttempted_)
    {
        blitTestAttempted_ = true;
        blitTestReady_ = graphics_.TestFramebufferBlit(leftTextureId_);
    }
    return blitTestReady_;
}

void GazeboCamera::Reset()
{
    if (cameraScene_ && cameraScene_->IsInitialized())
    {
        if (leftEye_)
            cameraScene_->DestroySensor(leftEye_);
        if (rightEye_)
            cameraScene_->DestroySensor(rightEye_);
    }
    leftEye_.reset();
    rightEye_.reset();
    cameraScene_.reset();
    stereoRenderAttempted_ = false;
    stereoRenderReady_ = false;
    textureValidationAttempted_ = false;
    textureValidationReady_ = false;
    blitTestAttempted_ = false;
    blitTestReady_ = false;
    leftTextureId_ = 0;
    rightTextureId_ = 0;
    stereoFrameCount_ = 0;
    leftWidth_ = rightWidth_ = 1024;
    leftHeight_ = rightHeight_ = 1024;
}
}
