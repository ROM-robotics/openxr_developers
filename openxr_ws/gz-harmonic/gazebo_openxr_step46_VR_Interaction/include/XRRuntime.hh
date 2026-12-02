#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <functional>
#include <utility>
#include <chrono>

#include <openxr/openxr.h>
#include "XRInput.hh"
#include "XRQuadLayer.hh"

struct __GLXcontextRec;

class XRRuntime
{
public:
    XRRuntime() = default;
    ~XRRuntime();

    XRRuntime(const XRRuntime &) = delete;
    XRRuntime &operator=(const XRRuntime &) = delete;

    bool Initialize();
    void Shutdown();

    bool IsInitialized() const;
    bool IsSessionRunning() const;
    bool PollEvents();
    bool RequestStop();
    bool CreateSessionFromCurrentContext();
    bool BeginXRFrame();
    bool EndXRFrame(uint32_t leftTexture, uint32_t rightTexture);
    bool RenderFrame(uint32_t leftTexture, uint32_t rightTexture);
    bool InspectViewConfiguration();
    bool CreateColorSwapchains();
    bool AreColorSwapchainsReady() const;
    bool HasCopiedStereoFrame() const;
    bool HasSubmittedProjectionLayer() const;
    bool IsTrackingUnavailable() const;
    bool GetEyeResolution(uint32_t eye, uint32_t &width,
                          uint32_t &height) const;

    XrInstance GetInstance() const;
    XrSystemId GetSystemId() const;
    XrSession GetSession() const;
    XrSpace GetLocalSpace() const;
    // X window of the GUI whose vsync would otherwise pace the VR loop.
    void SetWindowDrawable(unsigned long window) { windowDrawable_ = window; }
    const XRInput &Input() const { return input_; }
    XRInput &Input() { return input_; }

    // VR dashboard shown as a quad layer: off, floating above the left
    // controller, or head-locked in the lower part of the view.
    enum class DashboardMode { Off, Wrist, Hud };
    // Uploads a new dashboard image (RGBA, first row on top). Creates the
    // quad swapchain on the first call.
    bool UpdateDashboardImage(const uint8_t *rgba, uint32_t width,
                              uint32_t height);
    void SetDashboardMode(DashboardMode mode) { dashboardMode_ = mode; }
    DashboardMode GetDashboardMode() const { return dashboardMode_; }

    struct FrameStats
    {
        double fps = 0.0;          // VR loop rate over the last 120 frames
        double frameTimeMs = 0.0;  // CPU time of the last frame
        double budgetMs = 0.0;     // 1000 / display refresh rate
    };
    FrameStats GetFrameStats() const;

    std::string GetStatus() const;

    // AKM ADD
    void SetCalibrationPoseObserver(std::function<void(const XrPosef&)> cb)
    {
        calibrationPoseObserver_ = std::move(cb);
    }
    void SetTrackedViewsObserver(
        std::function<bool(const XrView &, const XrView &)> cb)
    {
        trackedViewsObserver_ = std::move(cb);
    }
    // AKM END


private:
    struct EyeSwapchain
    {
        XrSwapchain handle = XR_NULL_HANDLE;
        uint32_t width = 0;
        uint32_t height = 0;
        std::vector<uint32_t> textureIds;
    };

    enum class ViewLocationResult { Ready, TrackingUnavailable, Error };

    XrInstance instance_ = XR_NULL_HANDLE;
    XrSystemId systemId_ = XR_NULL_SYSTEM_ID;
    XrSession session_ = XR_NULL_HANDLE;
    XrSpace localSpace_ = XR_NULL_HANDLE;
    XrSpace viewSpace_ = XR_NULL_HANDLE;
    XRQuadLayer dashboardLayer_;
    DashboardMode dashboardMode_ = DashboardMode::Wrist;
    int64_t colorFormat_ = 0;
    double lastAppHz_ = 0.0;
    double lastBudgetMs_ = 0.0;
    XRInput input_;
    XrSessionState sessionState_ = XR_SESSION_STATE_UNKNOWN;
    __GLXcontextRec *sessionContext_ = nullptr;

    bool initialized_ = false;
    bool sessionRunning_ = false;
    bool exitRequested_ = false;
    bool viewConfigurationInspected_ = false;
    bool swapchainsReady_ = false;
    bool framePreparationFailed_ = false;
    bool stereoFrameCopied_ = false;
    bool projectionLayerSubmitted_ = false;
    bool trackingUnavailable_ = false;
    bool waitingForCameraReported_ = false;
    bool displayRefreshRateExtension_ = false;
    bool metaTouchPlusExtension_ = false;
    bool frameBegun_ = false;
    bool frameShouldRender_ = false;
    bool frameHasViews_ = false;
    bool frameSucceeded_ = true;
    XrFrameState activeFrameState_{XR_TYPE_FRAME_STATE};
    XrView activeViews_[2]{{XR_TYPE_VIEW}, {XR_TYPE_VIEW}};
    uint64_t frameCount_ = 0;
    std::chrono::steady_clock::time_point frameWindowStart_{};
    double lastBeginCpuMs_ = 0.0;
    double lastCameraRenderCpuMs_ = 0.0;
    std::vector<EyeSwapchain> eyeSwapchains_;

    std::string status_ = "Not initialized";

    bool Fail(const std::string &message, XrResult result);
    bool ProbeGraphicsContext() const;
    bool QueryStereoViews(std::vector<XrViewConfigurationView> &views);
    bool QuerySwapchainFormats(std::vector<int64_t> &formats);
    bool TestSwapchainImageCycle();
    bool CopyStereoFrame(uint32_t leftTexture, uint32_t rightTexture);
    ViewLocationResult LocateStereoViews(XrTime displayTime, XrView (&views)[2]);
    bool ProcessSwapchainImages(const uint32_t *sourceTextures);
    void RequestPreferredRefreshRate();
    void DisableVsync();
    bool vsyncDisabledReported_ = false;
    unsigned long windowDrawable_ = 0;
    void DestroyColorSwapchains();
    void DestroySession();

    // AKM ADD
    std::function<void(const XrPosef&)> calibrationPoseObserver_;
    std::function<bool(const XrView &, const XrView &)> trackedViewsObserver_;
    // AKM END

};
