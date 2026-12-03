#pragma once

#include <cstdint>

namespace vr
{
// GPU operations on textures of the simulator's render API (OpenGL today:
// Ogre2 renders GL textures and they are copied into OpenXR swapchain
// images). The render API is decided by the simulator's render engine, not
// by the OS. Render thread only, with the context current.
class IGraphicsBackend
{
public:
    virtual ~IGraphicsBackend() = default;

    virtual const char *Name() const = 0;
    // Copies `source` into `destination` (same size or scaled).
    virtual bool BlitTexture(uint32_t source, uint32_t destination) = 0;
    // Sanity checks on freshly rendered eye textures.
    virtual bool ValidateStereoTextures(uint32_t left, uint32_t right) = 0;
    virtual bool TestFramebufferBlit(uint32_t source) = 0;
    // Uploads RGBA pixels (first row on top) into a texture, leaving the
    // application's binding and pixel-store state unchanged.
    virtual bool UploadRGBA(uint32_t texture, uint32_t width, uint32_t height,
                            const uint8_t *rgba) = 0;
};
}
