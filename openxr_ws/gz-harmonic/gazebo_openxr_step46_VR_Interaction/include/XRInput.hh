// AKM ADD
#pragma once
#include <openxr/openxr.h>
#include <array>
#include <chrono>
#include <cstdint>

class XRInput
{
public:
    struct HandState
    {
        bool gripValid = false;
        bool aimValid = false;
        XrPosef gripPose{};
        XrPosef aimPose{};
        bool triggerActive = false;
        float trigger = 0.0f;
        bool squeezeActive = false;
        float squeeze = 0.0f;
        bool stickActive = false;
        float stickX = 0.0f;
        float stickY = 0.0f;
        bool stickClick = false;
        bool primary = false;    // X on the left hand, A on the right
        bool secondary = false;  // Y on the left hand, B on the right
    };

    bool Initialize(XrInstance instance, bool metaTouchPlusProfileAvailable = false);
    bool AttachSession(XrSession session);
    bool Update(XrSpace baseSpace, XrTime predictedDisplayTime);
    void LogCurrentInteractionProfiles();
    void ResetSession();
    void Destroy();
    // amplitude 0..1; haptics are applied on the render thread like the rest.
    bool Vibrate(unsigned int hand, float amplitude, float seconds);

    const HandState &Hand(unsigned int index) const { return handStates_.at(index); }
    // Action space of the grip pose; valid while the session is attached.
    XrSpace GripSpace(unsigned int hand) const { return gripSpaces_.at(hand); }
    const char *LastError() const { return lastError_.data(); }

private:
    bool Check(XrResult result, const char *where);
    bool CreatePoseAction(const char *name, const char *localized,
                          XrAction *action);
    bool CreateAction(const char *name, const char *localized,
                      XrActionType type, XrAction *action);
    XrPath Path(const char *path);
    void LogOncePerSecond();

    XrInstance instance_ = XR_NULL_HANDLE;
    XrSession session_ = XR_NULL_HANDLE;
    XrActionSet actionSet_ = XR_NULL_HANDLE;
    XrAction gripAction_ = XR_NULL_HANDLE;
    XrAction aimAction_ = XR_NULL_HANDLE;
    XrAction triggerAction_ = XR_NULL_HANDLE;
    XrAction squeezeAction_ = XR_NULL_HANDLE;
    XrAction thumbstickAction_ = XR_NULL_HANDLE;
    XrAction thumbstickClickAction_ = XR_NULL_HANDLE;
    XrAction hapticAction_ = XR_NULL_HANDLE;
    XrAction primaryAction_ = XR_NULL_HANDLE;
    XrAction secondaryAction_ = XR_NULL_HANDLE;
    std::array<XrPath, 2> handPaths_{};
    std::array<XrSpace, 2> gripSpaces_{};
    std::array<XrSpace, 2> aimSpaces_{};
    std::array<HandState, 2> handStates_{};
    std::array<char, 256> lastError_{};
    bool attached_ = false;
    bool initialProfilesLogged_ = false;
    std::chrono::steady_clock::time_point lastLogTime_{};
};
// AKM END
