#pragma once

#include <array>
#include <chrono>
#include <set>
#include <string>

#include <openxr/openxr.h>

#include "core/types/DeviceProfile.hh"
#include "core/types/InputFrame.hh"

namespace vr::xr
{
// One raw OpenXR action per logical input of the device profile, plus grip
// and aim poses and haptics per hand. Mapping logical inputs to actions is
// the core's job (bindings), so changing bindings never touches OpenXR.
class XRActionSet
{
public:
    // Suggests the device's interaction profile and every extra profile
    // whose extension is enabled.
    bool Initialize(XrInstance instance, const core::DeviceProfile &device,
                    const std::set<std::string> &enabledExtensions);
    bool AttachSession(XrSession session);
    // xrSyncActions and read every input; poses relative to `baseSpace`.
    bool Sync(XrSpace baseSpace, XrTime time, core::InputFrame &frame);
    void LogCurrentInteractionProfiles();
    void ResetSession();
    void Destroy();

    XrSession Session() const { return session_; }
    bool Attached() const { return attached_; }
    XrAction HapticAction(unsigned int hand) const { return haptic_.at(hand); }
    XrPath HandPath(unsigned int hand) const { return handPaths_.at(hand); }
    XrSpace GripSpace(unsigned int hand) const { return gripSpaces_.at(hand); }
    const char *LastError() const { return lastError_.data(); }

private:
    bool Check(XrResult result, const char *where);
    XrPath Path(const std::string &path);
    bool CreateAction(const std::string &name, XrActionType type,
                      bool perHand, XrAction *action);
    void LogOncePerSecond(const core::InputFrame &frame);

    XrInstance instance_ = XR_NULL_HANDLE;
    XrSession session_ = XR_NULL_HANDLE;
    XrActionSet actionSet_ = XR_NULL_HANDLE;
    std::array<XrAction, core::kLogicalInputCount> inputs_{};
    std::array<bool, core::kLogicalInputCount> bound_{};
    XrAction gripAction_ = XR_NULL_HANDLE;
    XrAction aimAction_ = XR_NULL_HANDLE;
    std::array<XrAction, 2> haptic_{};
    std::array<XrPath, 2> handPaths_{};
    std::array<XrSpace, 2> gripSpaces_{};
    std::array<XrSpace, 2> aimSpaces_{};
    std::array<char, 256> lastError_{};
    bool attached_ = false;
    bool initialProfilesLogged_ = false;
    std::chrono::steady_clock::time_point lastLogTime_{};
};
}
