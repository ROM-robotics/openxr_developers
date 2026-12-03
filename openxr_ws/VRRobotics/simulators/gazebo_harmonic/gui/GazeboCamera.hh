#pragma once

#include <array>
#include <cstdint>
#include <string>

#include <gz/math/Pose3.hh>
#include <gz/rendering/RenderTypes.hh>

#include "core/types/EyeView.hh"
#include "interfaces/IGraphicsBackend.hh"
#include "simulators/gazebo_harmonic/gui/GazeboScene.hh"

namespace vr::gazebo
{
// The two Ogre2 eye cameras in the Gazebo GUI scene. Ogre2 render is called
// once per frame, from the render event only (thread rule 1 and the frame
// order in REFACTOR.md section 7).
class GazeboCamera
{
public:
    GazeboCamera(GazeboScene &scene, IGraphicsBackend &graphics);

    void SetAntiAliasing(unsigned int samples) { msaa_ = samples; }
    // Saves one frame of each eye as PPM (debug aid).
    void SetDumpDirectory(const std::string &dir) { dumpDir_ = dir; }

    bool FindScene();
    bool CreateStereoCameras();
    bool ConfigureEyeResolution(uint32_t leftWidth, uint32_t leftHeight,
                                uint32_t rightWidth, uint32_t rightHeight);
    // Diagnostic render before a VR session exists.
    bool RenderStereoDiagnostic();
    bool UpdateStereoFrame();
    // VR frame: eyes at the world poses computed by the core, with the
    // runtime's per-eye (overscanned) field of view.
    bool RenderTrackedViews(const std::array<gz::math::Pose3d, 2> &eyeWorld,
                            const std::array<core::Fov, 2> &fov);

    bool ValidateStereoTextures();
    bool TestFramebufferBlit();
    bool StereoRenderAttempted() const { return stereoRenderAttempted_; }
    uint32_t GetLeftTextureId() const
    {
        return textureValidationReady_ ? leftTextureId_ : 0;
    }
    uint32_t GetRightTextureId() const
    {
        return textureValidationReady_ ? rightTextureId_ : 0;
    }
    uint64_t StereoFrameCount() const { return stereoFrameCount_; }
    void Reset();

private:
    void RenderEyes();
    bool CheckTextures(const char *what);

    GazeboScene &scene_;
    IGraphicsBackend &graphics_;
    gz::rendering::ScenePtr cameraScene_;
    gz::rendering::CameraPtr leftEye_;
    gz::rendering::CameraPtr rightEye_;
    unsigned int msaa_ = 4;
    std::string dumpDir_;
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
    uint64_t stereoFrameCount_ = 0;
};
}
