#pragma once

#include <array>
#include <cstdint>
#include <string>

#include "core/types/EyeView.hh"
#include "core/types/InputFrame.hh"
#include "core/visualization/VisualizationState.hh"

namespace vr
{
// Result of BeginFrame: what the runtime wants rendered this frame.
struct XRFrame
{
    bool shouldRender = false;
    bool hasViews = false;            // tracked eye views were located
    bool trackingUnavailable = false;
    std::array<core::EyeView, 2> views{};  // tracking space, overscanned FOV
    int64_t predictedDisplayTime = 0;
    int64_t predictedDisplayPeriodNs = 0;
};

// What EndFrame submits. Zero textures submit no projection layer.
struct FrameSubmission
{
    uint32_t leftTexture = 0;
    uint32_t rightTexture = 0;
    bool failed = false;   // the renderer could not produce this frame
    std::string error;
};

struct XRDeviceInfo
{
    std::string runtimeName;
    std::string systemName;
    std::string deviceProfile;   // device profile used for the bindings
    std::string detectedModel;   // e.g. "meta_quest_3s" ("" = unknown)
};

// Session, tracking, input, haptics and frame submission of an XR runtime.
// Every call must come from the render thread with the simulator's graphics
// context current (thread rule 1).
class IXRDriver
{
public:
    virtual ~IXRDriver() = default;

    virtual bool Initialize() = 0;
    virtual void Shutdown() = 0;
    virtual bool IsInitialized() const = 0;

    // Creates the session on the graphics context current on this thread.
    virtual bool CreateSession() = 0;
    virtual bool HasSession() const = 0;
    virtual bool IsSessionRunning() const = 0;
    // Session state events; false on an unrecoverable error.
    virtual bool PollEvents() = 0;
    virtual bool RequestStop() = 0;

    virtual bool InspectViewConfiguration() = 0;
    virtual bool CreateSwapchains() = 0;
    virtual bool SwapchainsReady() const = 0;
    virtual bool EyeResolution(uint32_t eye, uint32_t &width,
                               uint32_t &height) const = 0;

    // xrWaitFrame, xrBeginFrame, input sync, view location.
    virtual bool BeginFrame(XRFrame &frame) = 0;
    // Controllers as read by the last BeginFrame.
    virtual const core::InputFrame &Input() const = 0;
    // Copies the eye textures and calls xrEndFrame.
    virtual bool EndFrame(const FrameSubmission &submission) = 0;
    virtual uint32_t SubmittedLayers() const = 0;

    virtual bool HasCopiedStereoFrame() const = 0;
    virtual bool HasSubmittedProjectionLayer() const = 0;
    virtual bool IsTrackingUnavailable() const = 0;

    virtual bool Vibrate(unsigned int hand, float amplitude, float seconds) = 0;

    // Dashboard quad layer: off, above the left controller, or head-locked.
    virtual void SetOverlayMode(core::DashboardMode mode) = 0;
    // RGBA, first row on top. Creates the layer on first use.
    virtual bool UpdateOverlayImage(const uint8_t *rgba, uint32_t width,
                                    uint32_t height) = 0;

    virtual std::string StatusMessage() const = 0;
    virtual XRDeviceInfo Device() const = 0;
};
}
