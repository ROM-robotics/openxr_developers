#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <openxr/openxr.h>

#include "interfaces/IGraphicsBackend.hh"

namespace vr::xr
{
// The two eye swapchains (OpenGL images) and the per-frame copy of the
// simulator's eye textures into them.
class XRSwapchain
{
public:
    struct Eye
    {
        XrSwapchain handle = XR_NULL_HANDLE;
        uint32_t width = 0;
        uint32_t height = 0;
        std::vector<uint32_t> textureIds;
    };

    ~XRSwapchain() { Destroy(); }

    // Logs view sizes and formats once per session.
    bool Inspect(XrInstance instance, XrSystemId system, XrSession session,
                 std::string &status);
    // `renderScale` multiplies the recommended size (capped at the maximum).
    bool Create(XrInstance instance, XrSystemId system, XrSession session,
                float renderScale, std::string &status);
    void Destroy();

    // Acquire, wait, copy (or only cycle when `sources` is null), release,
    // for both eyes. `logFrame` adds the per-eye diagnostic line.
    bool Copy(IGraphicsBackend *graphics, const uint32_t *sources,
              bool logFrame, std::string &status);

    bool Ready() const { return ready_; }
    int64_t Format() const { return format_; }
    const Eye &EyeAt(std::size_t eye) const { return eyes_[eye]; }
    std::size_t Count() const { return eyes_.size(); }

private:
    bool QueryViews(XrInstance instance, XrSystemId system, XrSession session,
                    std::vector<XrViewConfigurationView> &views,
                    std::string &status);
    bool QueryFormats(XrSession session, std::vector<int64_t> &formats,
                      std::string &status);

    std::vector<Eye> eyes_;
    int64_t format_ = 0;
    bool ready_ = false;
};
}
