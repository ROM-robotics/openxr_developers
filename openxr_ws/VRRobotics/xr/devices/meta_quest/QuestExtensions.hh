#pragma once

#include <openxr/openxr.h>

// Meta / Oculus OpenXR extensions. Everything else in xr/openxr is plain
// OpenXR and works with any runtime and headset.
namespace vr::xr::quest
{
constexpr const char *kTouchControllerPlus = "XR_META_touch_controller_plus";
constexpr const char *kDisplayRefreshRate = "XR_FB_display_refresh_rate";

// Asks for `preferredHz` if the runtime lists it (XR_FB_display_refresh_rate).
void RequestDisplayRefreshRate(XrInstance instance, XrSession session,
                               float preferredHz);

// Logs XR_TYPE_EVENT_DATA_DISPLAY_REFRESH_RATE_CHANGED_FB; false for other
// events.
bool HandleRefreshRateEvent(const XrEventDataBuffer &event);
}
