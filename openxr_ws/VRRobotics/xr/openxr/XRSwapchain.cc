#include "xr/openxr/XRSwapchain.hh"

#define XR_USE_GRAPHICS_API_OPENGL
#include <openxr/openxr_platform.h>

#include <algorithm>
#include <iostream>
#include <limits>

namespace vr::xr
{
bool XRSwapchain::QueryViews(XrInstance instance, XrSystemId system,
                             XrSession session,
                             std::vector<XrViewConfigurationView> &views,
                             std::string &status)
{
    if (instance == XR_NULL_HANDLE || system == XR_NULL_SYSTEM_ID ||
        session == XR_NULL_HANDLE)
    {
        status = "OpenXR session is not ready for view inspection";
        return false;
    }
    constexpr XrViewConfigurationType viewType =
        XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
    uint32_t count = 0;
    XrResult result = xrEnumerateViewConfigurationViews(
        instance, system, viewType, 0, &count, nullptr);
    if (XR_FAILED(result) || count == 0)
    {
        status = XR_FAILED(result)
            ? "View configuration enumeration failed: " +
                std::to_string(static_cast<int>(result))
            : "No stereo view configurations available";
        return false;
    }
    views.assign(count, {XR_TYPE_VIEW_CONFIGURATION_VIEW});
    result = xrEnumerateViewConfigurationViews(instance, system, viewType,
                                               count, &count, views.data());
    if (XR_FAILED(result))
    {
        status = "Unable to read view configurations: " +
            std::to_string(static_cast<int>(result));
        return false;
    }
    if (count == 0 || count > views.size())
    {
        status = "Invalid stereo view configuration count";
        return false;
    }
    views.resize(count);
    return true;
}

bool XRSwapchain::QueryFormats(XrSession session, std::vector<int64_t> &formats,
                               std::string &status)
{
    uint32_t count = 0;
    XrResult result = xrEnumerateSwapchainFormats(session, 0, &count, nullptr);
    if (XR_FAILED(result) || count == 0)
    {
        status = XR_FAILED(result)
            ? "Swapchain format enumeration failed: " +
                std::to_string(static_cast<int>(result))
            : "No swapchain formats available";
        return false;
    }
    formats.resize(count);
    result = xrEnumerateSwapchainFormats(session, count, &count, formats.data());
    if (XR_FAILED(result))
    {
        status = "Unable to read swapchain formats: " +
            std::to_string(static_cast<int>(result));
        return false;
    }
    if (count == 0 || count > formats.size())
    {
        status = "Invalid swapchain format count";
        return false;
    }
    formats.resize(count);
    return true;
}

bool XRSwapchain::Inspect(XrInstance instance, XrSystemId system,
                          XrSession session, std::string &status)
{
    std::vector<XrViewConfigurationView> views;
    if (!QueryViews(instance, system, session, views, status))
        return false;
    std::cout << "[XRRuntime] View count: " << views.size() << std::endl;
    for (std::size_t i = 0; i < views.size(); ++i)
    {
        const auto &view = views[i];
        std::cout << "[XRRuntime] Eye " << i << " | Recommended: "
                  << view.recommendedImageRectWidth << "x"
                  << view.recommendedImageRectHeight << " | Maximum: "
                  << view.maxImageRectWidth << "x" << view.maxImageRectHeight
                  << " | Recommended samples: "
                  << view.recommendedSwapchainSampleCount << std::endl;
    }
    std::vector<int64_t> formats;
    if (!QueryFormats(session, formats, status))
        return false;
    std::cout << "[XRRuntime] Supported OpenGL formats:" << std::endl;
    for (const auto format : formats)
        std::cout << "  0x" << std::hex << format << std::dec << std::endl;
    return true;
}

bool XRSwapchain::Create(XrInstance instance, XrSystemId system,
                         XrSession session, float renderScale,
                         std::string &status)
{
    if (ready_)
        return true;
    std::vector<XrViewConfigurationView> views;
    if (!QueryViews(instance, system, session, views, status))
        return false;
    if (views.size() != 2)
    {
        status = "Expected two stereo views, got " + std::to_string(views.size());
        return false;
    }
    std::vector<int64_t> formats;
    if (!QueryFormats(session, formats, status))
        return false;
    constexpr int64_t srgb8Alpha8 = 0x8c43;
    constexpr int64_t rgba8 = 0x8058;
    const auto supported = [&](int64_t format)
    {
        return std::find(formats.begin(), formats.end(), format) != formats.end();
    };
    const int64_t selected =
        supported(srgb8Alpha8) ? srgb8Alpha8 : (supported(rgba8) ? rgba8 : 0);
    if (!selected)
    {
        status = "No compatible RGBA swapchain format";
        return false;
    }
    format_ = selected;

    eyes_.reserve(views.size());
    for (std::size_t eye = 0; eye < views.size(); ++eye)
    {
        const auto &view = views[eye];
        if (!view.recommendedImageRectWidth || !view.recommendedImageRectHeight ||
            !view.recommendedSwapchainSampleCount ||
            view.recommendedImageRectWidth >
                static_cast<uint32_t>(std::numeric_limits<int32_t>::max()) ||
            view.recommendedImageRectHeight >
                static_cast<uint32_t>(std::numeric_limits<int32_t>::max()))
        {
            status = "Invalid recommended swapchain dimensions or sample count";
            Destroy();
            return false;
        }

        eyes_.emplace_back();
        auto &swapchain = eyes_.back();
        const auto scaled = [renderScale](uint32_t recommended, uint32_t maximum)
        {
            uint32_t value =
                static_cast<uint32_t>(recommended * renderScale + 0.5f);
            if (maximum)
                value = std::min(value, maximum);
            return std::max(value, recommended);
        };
        swapchain.width =
            scaled(view.recommendedImageRectWidth, view.maxImageRectWidth);
        swapchain.height =
            scaled(view.recommendedImageRectHeight, view.maxImageRectHeight);

        XrSwapchainCreateInfo info{XR_TYPE_SWAPCHAIN_CREATE_INFO};
        info.usageFlags = XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT;
        info.format = selected;
        info.sampleCount = 1;
        info.width = swapchain.width;
        info.height = swapchain.height;
        info.faceCount = 1;
        info.arraySize = 1;
        info.mipCount = 1;
        XrResult result = xrCreateSwapchain(session, &info, &swapchain.handle);
        if (XR_FAILED(result))
        {
            status = "xrCreateSwapchain failed: " +
                std::to_string(static_cast<int>(result));
            Destroy();
            return false;
        }

        uint32_t imageCount = 0;
        result = xrEnumerateSwapchainImages(swapchain.handle, 0, &imageCount,
                                            nullptr);
        if (XR_FAILED(result) || imageCount == 0)
        {
            status = XR_FAILED(result)
                ? "Swapchain image count failed: " +
                    std::to_string(static_cast<int>(result))
                : "Swapchain has no images";
            Destroy();
            return false;
        }
        std::vector<XrSwapchainImageOpenGLKHR> images(
            imageCount, {XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_KHR});
        result = xrEnumerateSwapchainImages(
            swapchain.handle, imageCount, &imageCount,
            reinterpret_cast<XrSwapchainImageBaseHeader *>(images.data()));
        if (XR_FAILED(result))
        {
            status = "Swapchain image enumeration failed: " +
                std::to_string(static_cast<int>(result));
            Destroy();
            return false;
        }
        if (imageCount == 0 || imageCount > images.size())
        {
            status = "Invalid swapchain image count";
            Destroy();
            return false;
        }

        swapchain.textureIds.reserve(imageCount);
        std::cout << "[XRRuntime] Eye " << eye << " | Resolution: "
                  << swapchain.width << "x" << swapchain.height
                  << " | Image count: " << imageCount << " | Format: 0x"
                  << std::hex << selected << std::dec << std::endl;
        for (uint32_t i = 0; i < imageCount; ++i)
        {
            swapchain.textureIds.push_back(images[i].image);
            std::cout << "  Image[" << i << "] GL Texture ID: "
                      << images[i].image << std::endl;
        }
    }
    ready_ = true;
    std::cout << "[XRRuntime] Stereo Swapchains Ready" << std::endl;
    return true;
}

bool XRSwapchain::Copy(IGraphicsBackend *graphics, const uint32_t *sources,
                       bool logFrame, std::string &status)
{
    if (eyes_.size() != 2)
    {
        status = "Expected two ready eye swapchains";
        return false;
    }
    for (std::size_t eye = 0; eye < eyes_.size(); ++eye)
    {
        const auto &swapchain = eyes_[eye];
        XrSwapchainImageAcquireInfo acquire{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
        uint32_t index = 0;
        XrResult result = xrAcquireSwapchainImage(swapchain.handle, &acquire, &index);
        if (XR_FAILED(result))
        {
            status = "xrAcquireSwapchainImage failed for eye " +
                std::to_string(eye) + ": " +
                std::to_string(static_cast<int>(result));
            return false;
        }
        XrSwapchainImageWaitInfo wait{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
        wait.timeout = XR_INFINITE_DURATION;
        result = xrWaitSwapchainImage(swapchain.handle, &wait);
        if (result != XR_SUCCESS)
        {
            status = "xrWaitSwapchainImage failed for eye " +
                std::to_string(eye) + ": " +
                std::to_string(static_cast<int>(result));
            return false;
        }

        const bool validIndex = index < swapchain.textureIds.size();
        bool copied = validIndex;
        if (!validIndex)
        {
            status = "Invalid acquired image index for eye " +
                std::to_string(eye) + ": " + std::to_string(index);
        }
        else if (sources)
        {
            copied = graphics &&
                graphics->BlitTexture(sources[eye], swapchain.textureIds[index]);
            if (!copied)
                status = "OpenGL framebuffer copy failed for eye " +
                    std::to_string(eye);
            else if (logFrame)
                std::cout << "[XRRuntime] Eye " << eye << " | Source texture: "
                          << sources[eye] << " | XR texture: "
                          << swapchain.textureIds[index] << " | Copy SUCCESS"
                          << std::endl;
        }
        else if (logFrame)
        {
            std::cout << "[XRRuntime] Eye " << eye << " acquired image "
                      << index << " | Texture ID: "
                      << swapchain.textureIds[index] << std::endl;
        }

        XrSwapchainImageReleaseInfo release{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
        result = xrReleaseSwapchainImage(swapchain.handle, &release);
        if (XR_FAILED(result))
        {
            if (!copied)
                status += "\n";
            else
                status.clear();
            status += "xrReleaseSwapchainImage failed for eye " +
                std::to_string(eye) + ": " +
                std::to_string(static_cast<int>(result));
            return false;
        }
        if (!copied)
            return false;
    }
    return true;
}

void XRSwapchain::Destroy()
{
    for (auto &eye : eyes_)
    {
        if (eye.handle == XR_NULL_HANDLE)
            continue;
        const XrResult result = xrDestroySwapchain(eye.handle);
        if (XR_FAILED(result))
            std::cerr << "[XRRuntime] xrDestroySwapchain failed: "
                      << static_cast<int>(result) << std::endl;
    }
    eyes_.clear();
    ready_ = false;
}
}
