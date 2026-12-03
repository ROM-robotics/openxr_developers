#pragma once

#include <string>
#include <vector>

#include <openxr/openxr.h>

#include "core/types/DeviceProfile.hh"
#include "interfaces/IGraphicsBackend.hh"
#include "interfaces/IPlatform.hh"
#include "interfaces/IXRDriver.hh"
#include "xr/openxr/XRActionSet.hh"
#include "xr/openxr/XRFrameLoop.hh"
#include "xr/openxr/XRInstance.hh"
#include "xr/openxr/XRQuadLayer.hh"
#include "xr/openxr/XRSession.hh"
#include "xr/openxr/XRSwapchain.hh"

namespace vr::xr
{
struct OpenXRDriverOptions
{
    float renderScale = 1.0f;     // eye swapchain size multiplier
    float fovOverscan = 0.15f;
    float refreshHz = 90.0f;
    bool disableWindowVsync = true;
    std::string device = "auto";  // auto | device profile name
    std::string fallbackDevice = "meta_quest_touch";
    std::string expectedDevice;   // warning when the detected model differs
    std::vector<core::DeviceProfile> devices{core::DeviceProfile::MetaQuestTouch()};
};

// IXRDriver on OpenXR + OpenGL. Owns the OpenXR objects (RAII order:
// swapchains, quad layer, action spaces, view/local spaces, session,
// actions, instance) and borrows the platform's GL context binding and the
// graphics backend that copies the eye textures.
class OpenXRDriver : public IXRDriver
{
public:
    OpenXRDriver(IGraphicsContext &context, IGraphicsBackend &graphics,
                 OpenXRDriverOptions options = {});
    ~OpenXRDriver() override;
    OpenXRDriver(const OpenXRDriver &) = delete;
    OpenXRDriver &operator=(const OpenXRDriver &) = delete;

    bool Initialize() override;
    void Shutdown() override;
    bool IsInitialized() const override { return initialized_; }

    bool CreateSession() override;
    bool HasSession() const override
    {
        return session_.Handle() != XR_NULL_HANDLE;
    }
    bool IsSessionRunning() const override { return session_.Running(); }
    bool PollEvents() override;
    bool RequestStop() override;

    bool InspectViewConfiguration() override;
    bool CreateSwapchains() override;
    bool SwapchainsReady() const override { return swapchain_.Ready(); }
    bool EyeResolution(uint32_t eye, uint32_t &width,
                       uint32_t &height) const override;

    bool BeginFrame(XRFrame &frame) override;
    const core::InputFrame &Input() const override { return input_; }
    bool EndFrame(const FrameSubmission &submission) override;
    uint32_t SubmittedLayers() const override { return submittedLayers_; }

    bool HasCopiedStereoFrame() const override { return stereoFrameCopied_; }
    bool HasSubmittedProjectionLayer() const override
    {
        return projectionLayerSubmitted_;
    }
    bool IsTrackingUnavailable() const override { return trackingUnavailable_; }

    bool Vibrate(unsigned int hand, float amplitude, float seconds) override;
    void SetOverlayMode(core::DashboardMode mode) override { overlay_ = mode; }
    bool UpdateOverlayImage(const uint8_t *rgba, uint32_t width,
                            uint32_t height) override;

    std::string StatusMessage() const override { return status_; }
    XRDeviceInfo Device() const override { return device_; }

private:
    bool Fail(const std::string &status);
    const core::DeviceProfile &SelectDevice();
    void DestroySession();
    uint32_t BuildLayers(const XrCompositionLayerBaseHeader *(&layers)[2],
                         XrCompositionLayerProjectionView (&views)[2],
                         XrCompositionLayerProjection &projection,
                         XrCompositionLayerQuad &dashboard);

    IGraphicsContext &context_;
    IGraphicsBackend &graphics_;
    OpenXRDriverOptions options_;

    XRInstance instance_;
    XRActionSet actions_;
    XRSession session_;
    XRSwapchain swapchain_;
    XRQuadLayer quad_;
    XRFrameLoop frame_;

    core::InputFrame input_;
    XRDeviceInfo device_;
    core::DashboardMode overlay_ = core::DashboardMode::Wrist;
    XrView activeViews_[2]{{XR_TYPE_VIEW}, {XR_TYPE_VIEW}};
    std::string status_ = "Not initialized";
    uint32_t submittedLayers_ = 0;

    bool initialized_ = false;
    bool viewConfigurationInspected_ = false;
    bool framePreparationFailed_ = false;
    bool stereoFrameCopied_ = false;
    bool projectionLayerSubmitted_ = false;
    bool trackingUnavailable_ = false;
    bool waitingForCameraReported_ = false;
    bool frameShouldRender_ = false;
    bool frameHasViews_ = false;
    bool frameSucceeded_ = true;
};
}
