#include "XRQuadLayer.hh"

#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glx.h>

#define XR_USE_PLATFORM_XLIB
#define XR_USE_GRAPHICS_API_OPENGL
#include <openxr/openxr_platform.h>

#include <algorithm>
#include <iostream>

bool XRQuadLayer::Create(XrSession session, int64_t format, uint32_t width,
                         uint32_t height)
{
    Destroy();
    XrSwapchainCreateInfo info{XR_TYPE_SWAPCHAIN_CREATE_INFO};
    info.usageFlags = XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT |
                      XR_SWAPCHAIN_USAGE_SAMPLED_BIT;
    info.format = format;
    info.sampleCount = 1;
    info.width = width;
    info.height = height;
    info.faceCount = 1;
    info.arraySize = 1;
    info.mipCount = 1;
    if (XR_FAILED(xrCreateSwapchain(session, &info, &swapchain_)))
    {
        swapchain_ = XR_NULL_HANDLE;
        std::cerr << "[XRQuadLayer] xrCreateSwapchain failed" << std::endl;
        return false;
    }

    uint32_t count = 0;
    if (XR_FAILED(xrEnumerateSwapchainImages(swapchain_, 0, &count, nullptr)) ||
        count == 0)
    {
        Destroy();
        return false;
    }
    std::vector<XrSwapchainImageOpenGLKHR> images(
        count, {XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_KHR});
    if (XR_FAILED(xrEnumerateSwapchainImages(
            swapchain_, count, &count,
            reinterpret_cast<XrSwapchainImageBaseHeader *>(images.data()))))
    {
        Destroy();
        return false;
    }
    for (const auto &image : images)
        textures_.push_back(image.image);
    width_ = width;
    height_ = height;
    std::cout << "[XRQuadLayer] Created " << width << "x" << height
              << " swapchain with " << count << " images" << std::endl;
    return true;
}

bool XRQuadLayer::Upload(const uint8_t *rgba)
{
    if (swapchain_ == XR_NULL_HANDLE || !rgba)
        return false;
    uint32_t index = 0;
    XrSwapchainImageAcquireInfo acquire{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
    if (XR_FAILED(xrAcquireSwapchainImage(swapchain_, &acquire, &index)) ||
        index >= textures_.size())
        return false;
    XrSwapchainImageWaitInfo wait{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
    wait.timeout = XR_INFINITE_DURATION;
    const bool waited = xrWaitSwapchainImage(swapchain_, &wait) == XR_SUCCESS;

    if (waited)
    {
        // Leave the application's OpenGL state as it was found.
        GLint previousTexture = 0;
        GLint previousAlignment = 4;
        GLint previousRowLength = 0;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);
        glGetIntegerv(GL_UNPACK_ALIGNMENT, &previousAlignment);
        glGetIntegerv(GL_UNPACK_ROW_LENGTH, &previousRowLength);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
        glBindTexture(GL_TEXTURE_2D, textures_[index]);
        // OpenGL textures start at the bottom row, so the image is flipped.
        const size_t stride = static_cast<size_t>(width_) * 4;
        flipped_.resize(stride * height_);
        for (uint32_t row = 0; row < height_; ++row)
            std::copy(rgba + row * stride, rgba + (row + 1) * stride,
                      flipped_.begin() + (height_ - 1 - row) * stride);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, static_cast<GLsizei>(width_),
                        static_cast<GLsizei>(height_), GL_RGBA,
                        GL_UNSIGNED_BYTE, flipped_.data());
        glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture));
        glPixelStorei(GL_UNPACK_ALIGNMENT, previousAlignment);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, previousRowLength);
        glFlush();
        uploaded_ = true;
    }

    XrSwapchainImageReleaseInfo release{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
    const bool released = XR_SUCCEEDED(xrReleaseSwapchainImage(swapchain_, &release));
    return waited && released;
}

void XRQuadLayer::Destroy()
{
    if (swapchain_ != XR_NULL_HANDLE)
        xrDestroySwapchain(swapchain_);
    swapchain_ = XR_NULL_HANDLE;
    textures_.clear();
    uploaded_ = false;
    width_ = height_ = 0;
}

XrCompositionLayerQuad XRQuadLayer::Layer(XrSpace space, const XrPosef &pose,
                                          const XrExtent2Df &size) const
{
    XrCompositionLayerQuad layer{XR_TYPE_COMPOSITION_LAYER_QUAD};
    layer.layerFlags = XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT |
                       XR_COMPOSITION_LAYER_UNPREMULTIPLIED_ALPHA_BIT;
    layer.space = space;
    layer.eyeVisibility = XR_EYE_VISIBILITY_BOTH;
    layer.subImage.swapchain = swapchain_;
    layer.subImage.imageRect.offset = {0, 0};
    layer.subImage.imageRect.extent = {static_cast<int32_t>(width_),
                                       static_cast<int32_t>(height_)};
    layer.subImage.imageArrayIndex = 0;
    layer.pose = pose;
    layer.size = size;
    return layer;
}
