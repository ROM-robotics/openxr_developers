#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include <openxr/openxr.h>

struct __GLXcontextRec;

class XRRuntime
{
public:
    // [step11 head-tracking ထပ်တိုး] — xrLocateViews အောင်မြင်သည့် frame
    // တိုင်း ခေါ်မည့် callback များ။ TrackedViewsObserver က left/right
    // XrView ကို eye render အတွက် ပေးပို့ပြီး render success ပြန်ပေးသည်။
    // CalibrationPoseObserver က QuestCalibration သို့ head pose sample
    // တစ်ခုစီ ပေးပို့သည်။
    using TrackedViewsObserver =
        std::function<bool(const XrView &, const XrView &)>;
    using CalibrationPoseObserver = std::function<void(const XrPosef &)>;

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
    bool InspectViewConfiguration();
    bool CreateColorSwapchains();
    bool AreColorSwapchainsReady() const;
    bool RenderFrame(uint32_t leftTexture, uint32_t rightTexture);
    bool HasCopiedStereoFrame() const;
    bool HasSubmittedProjectionLayer() const;
    bool IsTrackingUnavailable() const;

    void SetTrackedViewsObserver(TrackedViewsObserver observer);
    void SetCalibrationPoseObserver(CalibrationPoseObserver observer);

    XrInstance GetInstance() const;
    XrSystemId GetSystemId() const;
    XrSession GetSession() const;
    XrSpace GetLocalSpace() const;

    std::string GetStatus() const;

private:
    struct EyeSwapchain
    {
        XrSwapchain handle = XR_NULL_HANDLE;
        uint32_t width = 0;
        uint32_t height = 0;
        std::vector<uint32_t> textureIds;
    };

    XrInstance instance_ = XR_NULL_HANDLE;
    XrSystemId systemId_ = XR_NULL_SYSTEM_ID;
    XrSession session_ = XR_NULL_HANDLE;
    XrSpace localSpace_ = XR_NULL_HANDLE;
    XrSessionState sessionState_ = XR_SESSION_STATE_UNKNOWN;
    __GLXcontextRec *sessionContext_ = nullptr;

    enum class ViewLocationResult { Ready, TrackingUnavailable, Error };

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
    bool trackedRenderFailureReported_ = false;
    uint64_t frameCount_ = 0;
    std::vector<EyeSwapchain> eyeSwapchains_;
    TrackedViewsObserver trackedViewsObserver_;
    CalibrationPoseObserver calibrationPoseObserver_;

    std::string status_ = "Not initialized";

    bool Fail(const std::string &message, XrResult result);
    bool ProbeGraphicsContext() const;
    void DestroySession();
    bool QueryStereoViews(std::vector<XrViewConfigurationView> &views);
    bool QuerySwapchainFormats(std::vector<int64_t> &formats);
    void DestroyColorSwapchains();
    bool CopyStereoFrame(uint32_t leftTexture, uint32_t rightTexture);
    bool ProcessSwapchainImages(const uint32_t *sourceTextures);
    ViewLocationResult LocateStereoViews(
        XrTime displayTime, XrView (&views)[2]);
};

