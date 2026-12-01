#pragma once

#include <chrono>
#include <cstdint>
#include <optional>
#include <cstdint>
#include <gz/math/Pose3.hh>
#include <gz/math/Quaternion.hh>
#include <gz/math/Vector3.hh>
#include <gz/rendering/RenderTypes.hh>
#include <openxr/openxr.h>

class XRCamera
{
public:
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
    gz::math::Pose3d worldAnchor_{0, 0, 2.0, 0, 0, 0};
};
