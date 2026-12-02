#pragma once

#include <cstdint>
#include <vector>

#include <openxr/openxr.h>

// A single-texture OpenXR swapchain used for a quad composition layer. The
// image is uploaded on demand with Upload(); between uploads the runtime keeps
// showing the last released image, so the layer can be submitted every frame
// while the content refreshes only a few times a second.
// Needs the OpenGL context of the session to be current.
class XRQuadLayer
{
public:
    ~XRQuadLayer() { Destroy(); }

    bool Create(XrSession session, int64_t format, uint32_t width,
                uint32_t height);
    // `rgba` is width * height * 4 bytes, first row at the top.
    bool Upload(const uint8_t *rgba);
    void Destroy();

    bool Ready() const { return uploaded_; }
    bool Created() const { return swapchain_ != XR_NULL_HANDLE; }
    uint32_t Width() const { return width_; }
    uint32_t Height() const { return height_; }

    XrCompositionLayerQuad Layer(XrSpace space, const XrPosef &pose,
                                 const XrExtent2Df &size) const;

private:
    XrSwapchain swapchain_ = XR_NULL_HANDLE;
    std::vector<uint32_t> textures_;
    std::vector<uint8_t> flipped_;
    uint32_t width_ = 0;
    uint32_t height_ = 0;
    bool uploaded_ = false;
};
