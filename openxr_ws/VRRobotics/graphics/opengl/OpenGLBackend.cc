#include "graphics/opengl/OpenGLBackend.hh"

#include <GL/gl.h>

#include <algorithm>

#include "graphics/opengl/TextureBlit.hh"
#include "graphics/opengl/TextureValidation.hh"

namespace vr::graphics
{
bool OpenGLBackend::BlitTexture(uint32_t source, uint32_t destination)
{
    return texture_blit::BlitTexture(source, destination);
}

bool OpenGLBackend::ValidateStereoTextures(uint32_t left, uint32_t right)
{
    return texture_validation::ValidateStereoTextures(left, right);
}

bool OpenGLBackend::TestFramebufferBlit(uint32_t source)
{
    return texture_blit::TestFramebufferBlit(source);
}

bool OpenGLBackend::UploadRGBA(uint32_t texture, uint32_t width,
                               uint32_t height, const uint8_t *rgba)
{
    if (!texture || !width || !height || !rgba || !glGetString(GL_VERSION))
        return false;
    // Leave the application's OpenGL state as it was found.
    GLint previousTexture = 0;
    GLint previousAlignment = 4;
    GLint previousRowLength = 0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &previousAlignment);
    glGetIntegerv(GL_UNPACK_ROW_LENGTH, &previousRowLength);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glBindTexture(GL_TEXTURE_2D, texture);
    // OpenGL textures start at the bottom row, so the image is flipped.
    const size_t stride = static_cast<size_t>(width) * 4;
    flipped_.resize(stride * height);
    for (uint32_t row = 0; row < height; ++row)
        std::copy(rgba + row * stride, rgba + (row + 1) * stride,
                  flipped_.begin() + (height - 1 - row) * stride);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, static_cast<GLsizei>(width),
                    static_cast<GLsizei>(height), GL_RGBA, GL_UNSIGNED_BYTE,
                    flipped_.data());
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture));
    glPixelStorei(GL_UNPACK_ALIGNMENT, previousAlignment);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, previousRowLength);
    glFlush();
    return true;
}
}
