#include "xr/openxr/XRHaptic.hh"

#include <algorithm>
#include <iostream>

namespace vr::xr
{
bool XRHaptic::Vibrate(XrSession session, XrAction action, unsigned int hand,
                       float amplitude, float seconds)
{
    if (session == XR_NULL_HANDLE || action == XR_NULL_HANDLE)
        return false;
    XrHapticVibration vibration{XR_TYPE_HAPTIC_VIBRATION};
    vibration.amplitude = std::clamp(amplitude, 0.0f, 1.0f);
    vibration.duration = static_cast<XrDuration>(seconds * 1e9);
    vibration.frequency = XR_FREQUENCY_UNSPECIFIED;
    XrHapticActionInfo info{XR_TYPE_HAPTIC_ACTION_INFO};
    info.action = action;
    const XrResult result = xrApplyHapticFeedback(
        session, &info, reinterpret_cast<const XrHapticBaseHeader *>(&vibration));
    if (XR_FAILED(result))
    {
        std::cerr << "[XRInput] xrApplyHapticFeedback returned XrResult "
                  << static_cast<int>(result) << std::endl;
        return false;
    }
    std::cout << "[XRInput] haptic " << (hand == 0 ? "left" : "right")
              << " amplitude=" << vibration.amplitude << " duration="
              << seconds << " s" << std::endl;
    return true;
}
}
