#pragma once

#include <cstdint>
#include <string>

#include <openxr/openxr.h>

namespace vr::xr
{
// xrWaitFrame / xrBeginFrame / xrLocateViews / xrEndFrame for one frame, and
// the frame counter used to rate-limit diagnostics.
class XRFrameLoop
{
public:
    enum class Location { Ready, TrackingUnavailable, Error };

    bool Begin(XrSession session, std::string &status);
    Location Locate(XrSession session, XrSpace space, XrView (&views)[2],
                    std::string &status);
    // Ends the begun frame; counts it on success.
    bool End(XrSession session, const XrCompositionLayerBaseHeader *const *layers,
             uint32_t layerCount, std::string &status);

    // Widens each tangent by `overscan` so the compositor's reprojection
    // shows image instead of black edges when the head turns.
    static void Overscan(XrView (&views)[2], float overscan);

    const XrFrameState &State() const { return state_; }
    bool Begun() const { return begun_; }
    uint64_t Count() const { return count_; }
    // Every 120th frame logs per-eye diagnostics.
    bool LogThisFrame() const { return (count_ + 1) % 120 == 0; }
    void Reset()
    {
        begun_ = false;
        count_ = 0;
    }

private:
    XrFrameState state_{XR_TYPE_FRAME_STATE};
    bool begun_ = false;
    uint64_t count_ = 0;
};
}
