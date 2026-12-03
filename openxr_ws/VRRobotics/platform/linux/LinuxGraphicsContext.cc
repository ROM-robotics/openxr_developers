#include "platform/linux/LinuxGraphicsContext.hh"

#include <GL/gl.h>
#include <GL/glx.h>
#include <X11/Xlib.h>

#define XR_USE_PLATFORM_XLIB
#define XR_USE_GRAPHICS_API_OPENGL
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>

#include <iostream>
#include <sstream>

namespace vr::platform
{
struct LinuxGraphicsContext::Binding
{
    XrGraphicsBindingOpenGLXlibKHR xr{XR_TYPE_GRAPHICS_BINDING_OPENGL_XLIB_KHR};
};

LinuxGraphicsContext::LinuxGraphicsContext() = default;
LinuxGraphicsContext::~LinuxGraphicsContext() = default;

bool LinuxGraphicsContext::HasCurrentContext() const
{
    return glXGetCurrentDisplay() && glXGetCurrentContext() &&
           glXGetCurrentDrawable();
}

std::string LinuxGraphicsContext::Describe() const
{
    const auto text = [](GLenum name)
    {
        const auto *value = glGetString(name);
        return value ? reinterpret_cast<const char *>(value) : "?";
    };
    std::ostringstream out;
    out << "OpenGL Vendor: " << text(GL_VENDOR)
        << "\nOpenGL Renderer: " << text(GL_RENDERER)
        << "\nOpenGL Version: " << text(GL_VERSION);
    return out.str();
}

bool LinuxGraphicsContext::CaptureCurrent(std::string &error)
{
    Release();
    if (!HasCurrentContext())
    {
        std::cout << "[XRRuntime] No current GLX context" << std::endl;
        error = "No current GLX context in render event";
        return false;
    }
    std::cout << "[XRRuntime] GLX Context Ready\n" << Describe() << std::endl;

    Display *display = glXGetCurrentDisplay();
    GLXContext context = glXGetCurrentContext();
    GLXDrawable drawable = glXGetCurrentDrawable();
    int configId = 0;
    int screen = 0;
    if (glXQueryContext(display, context, GLX_FBCONFIG_ID, &configId) != 0 ||
        glXQueryContext(display, context, GLX_SCREEN, &screen) != 0)
    {
        error = "GLX context query failed";
        return false;
    }

    const int attributes[] = {GLX_FBCONFIG_ID, configId, None};
    int configCount = 0;
    GLXFBConfig *configs =
        glXChooseFBConfig(display, screen, attributes, &configCount);
    if (!configs || configCount == 0)
    {
        if (configs)
            XFree(configs);
        error = "GLX FBConfig not found";
        return false;
    }
    const GLXFBConfig config = configs[0];
    XFree(configs);

    int visualId = 0;
    if (glXGetFBConfigAttrib(display, config, GLX_VISUAL_ID, &visualId) != 0 ||
        visualId == 0)
    {
        error = "GLX Visual ID unavailable";
        return false;
    }

    binding_ = std::make_unique<Binding>();
    binding_->xr.xDisplay = display;
    binding_->xr.visualid = static_cast<uint32_t>(visualId);
    binding_->xr.glxFBConfig = config;
    binding_->xr.glxDrawable = drawable;
    binding_->xr.glxContext = context;
    context_ = context;
    return true;
}

void LinuxGraphicsContext::Release()
{
    binding_.reset();
    context_ = nullptr;
}

bool LinuxGraphicsContext::IsCapturedContextCurrent() const
{
    return context_ && glXGetCurrentContext() == context_;
}

const void *LinuxGraphicsContext::OpenXRGraphicsBinding() const
{
    return binding_ ? &binding_->xr : nullptr;
}

void LinuxGraphicsContext::DisableVsync()
{
    // The VR loop runs on the Gazebo GUI render event, which is paced by the
    // GUI window's vsync (60 Hz monitor). xrWaitFrame already paces the loop
    // to the headset, so the window must not hold it back. The render event
    // uses an offscreen surface; the swap that paces it belongs to the GUI
    // window, whose id the plugin reports.
    Display *display = glXGetCurrentDisplay();
    const GLXDrawable drawable =
        window_ ? static_cast<GLXDrawable>(window_) : glXGetCurrentDrawable();
    if (!display || !drawable)
        return;
    using SwapIntervalFn = void (*)(Display *, GLXDrawable, int);
    const auto swapInterval = reinterpret_cast<SwapIntervalFn>(
        glXGetProcAddressARB(
            reinterpret_cast<const GLubyte *>("glXSwapIntervalEXT")));
    if (!swapInterval)
        return;
    swapInterval(display, drawable, 0);
    if (!vsyncReported_)
    {
        vsyncReported_ = true;
        std::cout << "[XRRuntime] GUI window vsync disabled so the VR loop "
                     "can run at the headset refresh rate" << std::endl;
    }
}
}
