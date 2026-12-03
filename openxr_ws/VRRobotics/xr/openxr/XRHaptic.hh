#pragma once

#include <openxr/openxr.h>

namespace vr::xr
{
// Controller vibration through the per-hand haptic actions.
class XRHaptic
{
public:
    // `amplitude` 0..1 (clamped). Render thread, attached session only.
    static bool Vibrate(XrSession session, XrAction action, unsigned int hand,
                        float amplitude, float seconds);
};
}
