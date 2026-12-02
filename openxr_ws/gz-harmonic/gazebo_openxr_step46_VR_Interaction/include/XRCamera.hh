#pragma once

#include <chrono>
#include <cstdint>
#include <functional>
#include <optional>
#include <cstdint>
#include <gz/math/Pose3.hh>
#include <gz/math/Quaternion.hh>
#include <gz/math/Vector3.hh>
#include <gz/rendering/RenderTypes.hh>
#include <openxr/openxr.h>

#include "XRControllerRenderer.hh"
#include "XRInteractionManager.hh"
#include "XRInput.hh"

class XRCamera
{
public:
    // Latest controller state; drawn on the next UpdateTrackedViews() call.
    void SetControllerStates(const XRInput::HandState &left,
                             const XRInput::HandState &right);
    void HideControllers();
    void SetObjectPoseSink(XRInteractionManager::PoseSink sink)
    {
        interaction_.SetPoseSink(std::move(sink));
    }
    void SetObjectReleaseSink(XRInteractionManager::ReleaseSink sink)
    {
        interaction_.SetReleaseSink(std::move(sink));
    }
    void SetEligibleFilter(XRInteractionManager::EligibleFilter filter)
    {
        interaction_.SetEligibleFilter(std::move(filter));
    }
    void SetHapticSink(XRInteractionManager::HapticSink sink)
    {
        interaction_.SetHapticSink(std::move(sink));
    }
    // Multiplies the walking speed (1 = normal).
    void SetSpeedScale(double scale) { speedScale_ = scale; }
    // Tracking space to Gazebo world, shared by eyes and controllers.
    std::optional<gz::math::Pose3d> TrackingToWorld() const;
    bool FindScene();
    bool CreateStereoCameras();
    bool ConfigureEyeResolution(uint32_t leftWidth, uint32_t leftHeight,
                                uint32_t rightWidth, uint32_t rightHeight);
    bool RenderStereoDiagnostic();
    bool UpdateStereoFrame();
    bool UpdateTrackedViews(const XrView &leftView, const XrView &rightView);
    void RequestRecenter();
    bool ValidateStereoTextures();
    bool TestFramebufferBlit();
    bool StereoRenderAttempted() const;
    uint32_t GetLeftTextureId() const;
    uint32_t GetRightTextureId() const;
    std::uint64_t StereoFrameCount() const;
    void Reset();

private:
    static inline const gz::math::Pose3d kDefaultAnchor{0, 0, 2.0, 0, 0, 0};
    void ApplyLocomotion(const gz::math::Pose3d &headInTracking);
    void UpdateControllers(const std::optional<gz::math::Pose3d> &trackingToWorld);
    gz::rendering::ScenePtr scene_;
    gz::rendering::CameraPtr leftEye_;
    gz::rendering::CameraPtr rightEye_;
    bool sceneWaitReported_ = false;
    bool stereoRenderAttempted_ = false;
    bool stereoRenderReady_ = false;
    bool textureValidationAttempted_ = false;
    bool textureValidationReady_ = false;
    bool blitTestAttempted_ = false;
    bool blitTestReady_ = false;
    uint32_t leftTextureId_ = 0;
    uint32_t rightTextureId_ = 0;
    uint32_t leftWidth_ = 1024;
    uint32_t leftHeight_ = 1024;
    uint32_t rightWidth_ = 1024;
    uint32_t rightHeight_ = 1024;
    std::chrono::steady_clock::time_point lastStereoRender_{};
    std::uint64_t stereoFrameCount_ = 0;
    bool recenterRequested_ = false;
    std::optional<gz::math::Pose3d> neutralTrackingPose_;
    gz::math::Pose3d worldAnchor_ = kDefaultAnchor;
    std::chrono::steady_clock::time_point lastLocomotion_{};
    std::chrono::steady_clock::time_point lastMoveLog_{};
    double speedScale_ = 1.0;
    XRControllerRenderer controllers_;
    XRInteractionManager interaction_;
    XRInput::HandState leftHand_;
    XRInput::HandState rightHand_;
};
