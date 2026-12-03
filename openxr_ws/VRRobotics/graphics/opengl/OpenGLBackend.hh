#pragma once

#include <vector>

#include "interfaces/IGraphicsBackend.hh"

namespace vr::graphics
{
// OpenGL implementation. No window-system code: it only needs a current
// context, which the platform backend provides.
class OpenGLBackend : public IGraphicsBackend
{
public:
    const char *Name() const override { return "opengl"; }
    bool BlitTexture(uint32_t source, uint32_t destination) override;
    bool ValidateStereoTextures(uint32_t left, uint32_t right) override;
    bool TestFramebufferBlit(uint32_t source) override;
    bool UploadRGBA(uint32_t texture, uint32_t width, uint32_t height,
                    const uint8_t *rgba) override;

private:
    std::vector<uint8_t> flipped_;
};
}
