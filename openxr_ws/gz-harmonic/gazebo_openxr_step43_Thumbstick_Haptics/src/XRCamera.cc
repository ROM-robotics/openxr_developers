#include "XRCamera.hh"
#include "TextureBlit.hh"
#include "TextureValidation.hh"
#include "XRPoseConverter.hh"
#include "XRLocomotion.hh"

#include <iostream>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <string>

#include <gz/math/Angle.hh>
#include <gz/math/Matrix4.hh>
#include <gz/math/Pose3.hh>
#include <gz/rendering/Camera.hh>
#include <gz/rendering/Image.hh>
#include <gz/rendering/RenderEngine.hh>
#include <gz/rendering/RenderingIface.hh>
#include <gz/rendering/Scene.hh>
#include <gz/rendering/Visual.hh>

namespace
{
unsigned int EyeAntiAliasing()
{
    static const unsigned int samples = []
    {
        const char *env = std::getenv("GZ_OPENXR_MSAA");
        const long value = env ? std::atol(env) : 4;
        return value >= 0 && value <= 16 ? static_cast<unsigned int>(value) : 4u;
    }();
    return samples;
}

// Debug aid: GZ_OPENXR_DUMP_DIR saves one frame of each eye as a PPM.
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
}

bool XRCamera::FindScene()
{
    if (scene_ && scene_->IsInitialized() && scene_->RootVisual())
    {
        return true;
    }

    if (scene_)
    {
        Reset();
    }

    const auto engines = gz::rendering::loadedEngines();
    if (engines.size() == 1)
    {
        auto *engine = gz::rendering::engine(engines[0]);
        if (engine && engine->SceneCount() == 1)
        {
            auto candidate = engine->SceneByIndex(0);
            if (candidate && candidate->IsInitialized() &&
                candidate->RootVisual())
            {
                scene_ = candidate;
                sceneWaitReported_ = false;
                std::cout << "[XRCamera] Gazebo Scene Ready\n"
                          << "Rendering Engine: " << engines[0]
                          << "\nScene Name: " << scene_->Name()
                          << "\nRoot Visual: Available" << std::endl;
                return true;
            }
        }
    }

    if (!sceneWaitReported_)
    {
        std::cerr << "[XRCamera] Waiting for exactly one initialized "
                     "render engine and scene" << std::endl;
        sceneWaitReported_ = true;
    }
    return false;
}

bool XRCamera::CreateStereoCameras()
{
    if (!scene_ || !scene_->IsInitialized() || !scene_->RootVisual())
    {
        std::cerr << "[XRCamera] Scene is not ready" << std::endl;
        return false;
    }
    if (leftEye_ && rightEye_)
    {
        return true;
    }

    const auto createEye = [&](const std::string &name,
                               uint32_t width, uint32_t height)
    {
        auto camera = scene_->CreateCamera(name);
        if (camera)
        {
            camera->SetImageWidth(width);
            camera->SetImageHeight(height);
            camera->SetAspectRatio(static_cast<double>(width) / height);
            camera->SetNearClipPlane(0.05);
            camera->SetFarClipPlane(1000.0);
            // Far geometry shimmers without MSAA at VR pixel densities.
            // GZ_OPENXR_MSAA=0 disables it.
            camera->SetAntiAliasing(EyeAntiAliasing());
            scene_->RootVisual()->AddChild(camera);
            camera->SetWorldPose(worldAnchor_);
        }
        return camera;
    };

    leftEye_ = createEye("xr_left_eye", leftWidth_, leftHeight_);
    rightEye_ = createEye("xr_right_eye", rightWidth_, rightHeight_);
    if (!leftEye_ || !rightEye_)
    {
        std::cerr << "[XRCamera] Stereo camera creation failed" << std::endl;
        Reset();
        return false;
    }

    std::cout << "[XRCamera] Stereo Cameras Created\n"
              << "Left: " << leftEye_->Name()
              << "\nRight: " << rightEye_->Name()
              << "\nResolution: " << leftWidth_ << " x " << leftHeight_
              << " left, " << rightWidth_ << " x " << rightHeight_
              << " right\nEye poses: runtime supplied" << std::endl;
    return true;
}

bool XRCamera::ConfigureEyeResolution(
    uint32_t leftWidth, uint32_t leftHeight,
    uint32_t rightWidth, uint32_t rightHeight)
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

bool XRCamera::RenderStereoDiagnostic()
{
    if (stereoRenderReady_)
    {
        return true;
    }
    if (stereoRenderAttempted_)
    {
        return false;
    }
    if (!scene_ || !scene_->IsInitialized() || !leftEye_ || !rightEye_)
    {
        std::cerr << "[XRCamera] Scene or stereo cameras are not ready" << std::endl;
        return false;
    }

    stereoRenderAttempted_ = true;
    std::cout << "[XRCamera] Starting coordinated stereo render" << std::endl;
    scene_->PreRender();
    leftEye_->Render();
    rightEye_->Render();
    leftEye_->PostRender();
    rightEye_->PostRender();
    scene_->PostRender();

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
    lastStereoRender_ = std::chrono::steady_clock::now();
    std::cout << "[XRCamera] Coordinated Stereo Render SUCCESS" << std::endl;
    return true;
}

bool XRCamera::UpdateStereoFrame()
{
    if (!stereoRenderReady_ || !scene_ || !scene_->IsInitialized() ||
        !leftEye_ || !rightEye_)
    {
        std::cerr << "[XRCamera] Stereo frame update is not ready" << std::endl;
        return false;
    }

    using Clock = std::chrono::steady_clock;
    scene_->PreRender();
    leftEye_->Render();
    rightEye_->Render();
    leftEye_->PostRender();
    rightEye_->PostRender();
    scene_->PostRender();
    lastStereoRender_ = Clock::now();

    const uint32_t left = leftEye_->RenderTextureGLId();
    const uint32_t right = rightEye_->RenderTextureGLId();
    if (!left || !right || left == right)
    {
        textureValidationReady_ = false;
        std::cerr << "[XRCamera] Invalid updated stereo textures" << std::endl;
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
            std::cerr << "[XRCamera] Updated stereo texture validation failed"
                      << std::endl;
            return false;
        }
    }
    ++stereoFrameCount_;
    if (stereoFrameCount_ % 60 == 0)
    {
        std::cout << "[XRCamera] Continuous Stereo Frame: " << stereoFrameCount_
                  << " | Left: " << leftTextureId_
                  << " | Right: " << rightTextureId_ << std::endl;
    }
    return true;
}

bool XRCamera::UpdateTrackedViews(const XrView &leftView,
                                  const XrView &rightView)
{
    if (!stereoRenderReady_ || !scene_ || !scene_->IsInitialized() ||
        !leftEye_ || !rightEye_)
    {
        return false;
    }

    const auto leftPose = XRPoseConverter::Convert(leftView.pose);
    const auto rightPose = XRPoseConverter::Convert(rightView.pose);
    // Only the yaw of the head defines "forward". Keeping pitch and roll would
    // tilt the whole world when the first tracked pose is not level, for
    // example while the headset is being picked up.
    const gz::math::Pose3d trackingPose(
        (leftPose.Pos() + rightPose.Pos()) * 0.5,
        gz::math::Quaterniond(0, 0, leftPose.Rot().Yaw()));
    if (!neutralTrackingPose_ || recenterRequested_)
    {
        neutralTrackingPose_ = trackingPose;
        recenterRequested_ = false;
        std::cout << "[XRCamera] Tracking origin aligned to Gazebo world "
                     "anchor (0, 0, 2) m, neutral yaw "
                  << leftPose.Rot().Yaw() * 180.0 / M_PI << " deg" << std::endl;
    }
    ApplyLocomotion(leftPose);
    const auto updateEye = [&](const gz::rendering::CameraPtr &eye,
                               const gz::math::Pose3d &eyePose,
                               const XrFovf &fov)
    {
        eye->SetWorldPose(worldAnchor_ * neutralTrackingPose_->Inverse() * eyePose);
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
        projection.Set(
            2.0 * invW, 0, (right + left) * invW, 0,
            0, 2.0 * invH, (up + down) * invH, 0,
            0, 0, -(farClip + nearClip) / (farClip - nearClip),
            -2.0 * farClip * nearClip / (farClip - nearClip),
            0, 0, -1, 0);
        eye->SetProjectionMatrix(projection);
        return true;
    };
    if (!updateEye(leftEye_, leftPose, leftView.fov) ||
        !updateEye(rightEye_, rightPose, rightView.fov))
    {
        std::cerr << "[XRCamera] Invalid runtime per-eye FOV" << std::endl;
        return false;
    }

    UpdateControllers(TrackingToWorld());

    // XRRuntime invokes this callback after xrLocateViews and before copying
    // the camera textures into the OpenXR swapchains.
    scene_->PreRender();
    leftEye_->Render();
    rightEye_->Render();
    leftEye_->PostRender();
    rightEye_->PostRender();
    scene_->PostRender();
    lastStereoRender_ = std::chrono::steady_clock::now();

    const uint32_t left = leftEye_->RenderTextureGLId();
    const uint32_t right = rightEye_->RenderTextureGLId();
    if (!left || !right || left == right)
    {
        textureValidationReady_ = false;
        std::cerr << "[XRCamera] Invalid tracked stereo textures" << std::endl;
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
            std::cerr << "[XRCamera] Tracked stereo texture validation failed"
                      << std::endl;
            return false;
        }
    }

    if (const char *dumpDir = std::getenv("GZ_OPENXR_DUMP_DIR"))
    {
        if (stereoFrameCount_ == 300)
        {
            DumpEyeImage(leftEye_, std::string(dumpDir) + "/left_eye.ppm");
            DumpEyeImage(rightEye_, std::string(dumpDir) + "/right_eye.ppm");
        }
    }

    ++stereoFrameCount_;
    return true;
}

void XRCamera::RequestRecenter()
{
    recenterRequested_ = true;
}

void XRCamera::SetControllerStates(const XRInput::HandState &left,
                                   const XRInput::HandState &right)
{
    leftHand_ = left;
    rightHand_ = right;
}

void XRCamera::HideControllers()
{
    leftHand_ = {};
    rightHand_ = {};
    if (controllers_.Created())
        UpdateControllers(std::nullopt);
}

void XRCamera::UpdateControllers(
    const std::optional<gz::math::Pose3d> &trackingToWorld)
{
    const auto hands = XRControllerMapper::MapBoth(
        trackingToWorld, leftHand_, rightHand_);
    // The controller's own ray must not block the object ray query.
    controllers_.HideAll();
    const auto results = interaction_.Update(scene_, hands);
    std::array<double, 2> rayLengths;
    for (unsigned int i = 0; i < 2; ++i)
    {
        rayLengths[i] = results[i].hitDistance > 0.0
            ? results[i].hitDistance : XRControllerRenderer::kRayLength;
    }
    controllers_.Update(scene_, hands, rayLengths);
}

void XRCamera::ApplyLocomotion(const gz::math::Pose3d &headInTracking)
{
    const auto now = std::chrono::steady_clock::now();
    const double dt = lastLocomotion_.time_since_epoch().count() == 0
        ? 0.0 : std::chrono::duration<double>(now - lastLocomotion_).count();
    lastLocomotion_ = now;

    // The right stick click toggles pause/play once per press.
    const bool click = rightHand_.stickClick;
    if (click && !stickClickHeld_ && pauseToggle_)
        pauseToggle_();
    stickClickHeld_ = click;

    const auto toWorld = TrackingToWorld();
    if (!toWorld)
        return;
    const gz::math::Pose3d headInWorld = *toWorld * headInTracking;
    const auto previous = worldAnchor_;
    worldAnchor_ = XRLocomotion::Step(
        worldAnchor_, headInWorld.Pos(), headInWorld.Rot().Yaw(),
        leftHand_.stickX, leftHand_.stickY, rightHand_.stickX, dt);

    // Log while the rig moves, at most once a second.
    const bool moving = !(worldAnchor_.Pos() == previous.Pos()) ||
                        !(worldAnchor_.Rot() == previous.Rot());
    if (moving && now - lastMoveLog_ >= std::chrono::seconds(1))
    {
        lastMoveLog_ = now;
        std::cout << "[XRMove] anchor=(" << worldAnchor_.Pos().X() << ", "
                  << worldAnchor_.Pos().Y() << ", " << worldAnchor_.Pos().Z()
                  << ") yaw=" << worldAnchor_.Rot().Yaw() * 180.0 / M_PI
                  << " deg" << std::endl;
    }
}

std::optional<gz::math::Pose3d> XRCamera::TrackingToWorld() const
{
    if (!neutralTrackingPose_)
        return std::nullopt;
    return worldAnchor_ * neutralTrackingPose_->Inverse();
}

bool XRCamera::StereoRenderAttempted() const
{
    return stereoRenderAttempted_;
}

uint32_t XRCamera::GetLeftTextureId() const
{
    return textureValidationReady_ ? leftTextureId_ : 0;
}

uint32_t XRCamera::GetRightTextureId() const
{
    return textureValidationReady_ ? rightTextureId_ : 0;
}

std::uint64_t XRCamera::StereoFrameCount() const
{
    return stereoFrameCount_;
}

bool XRCamera::ValidateStereoTextures()
{
    if (!stereoRenderReady_ || !leftEye_ || !rightEye_)
    {
        std::cerr << "[XRCamera] Stereo textures are not ready" << std::endl;
        return false;
    }
    if (!textureValidationAttempted_)
    {
        textureValidationAttempted_ = true;
        textureValidationReady_ = texture_validation::ValidateStereoTextures(
            leftTextureId_, rightTextureId_);
    }
    return textureValidationReady_;
}

bool XRCamera::TestFramebufferBlit()
{
    if (!textureValidationReady_ || !leftEye_)
    {
        std::cerr << "[XRCamera] Stereo texture validation is not ready" << std::endl;
        return false;
    }
    if (!blitTestAttempted_)
    {
        blitTestAttempted_ = true;
        blitTestReady_ =
            texture_blit::TestFramebufferBlit(leftTextureId_);
    }
    return blitTestReady_;
}

void XRCamera::Reset()
{
    controllers_.Reset();
    interaction_.Reset();
    leftHand_ = {};
    rightHand_ = {};
    if (scene_ && scene_->IsInitialized())
    {
        if (leftEye_)
        {
            scene_->DestroySensor(leftEye_);
        }
        if (rightEye_)
        {
            scene_->DestroySensor(rightEye_);
        }
    }

    leftEye_.reset();
    rightEye_.reset();
    scene_.reset();
    sceneWaitReported_ = false;
    stereoRenderAttempted_ = false;
    stereoRenderReady_ = false;
    textureValidationAttempted_ = false;
    textureValidationReady_ = false;
    blitTestAttempted_ = false;
    blitTestReady_ = false;
    leftTextureId_ = 0;
    rightTextureId_ = 0;
    lastStereoRender_ = {};
    stereoFrameCount_ = 0;
    neutralTrackingPose_.reset();
    worldAnchor_ = kDefaultAnchor;
    lastLocomotion_ = {};
    stickClickHeld_ = false;
    recenterRequested_ = false;
    leftWidth_ = rightWidth_ = 1024;
    leftHeight_ = rightHeight_ = 1024;
}
