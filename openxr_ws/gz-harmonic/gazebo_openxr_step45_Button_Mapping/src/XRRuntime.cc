#include "XRRuntime.hh"
#include "TextureBlit.hh"

#include <GL/gl.h>
#include <GL/glx.h>
#include <X11/Xlib.h>
#include "XRPoseConverter.hh"

#define XR_USE_PLATFORM_XLIB
#define XR_USE_GRAPHICS_API_OPENGL
#include <openxr/openxr_platform.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <limits>
#include <sstream>
#include <vector>

namespace
{
float FovOverscan();

float RenderScale()
{
    // 1 = the runtime's recommended size. Larger values sharpen the image but
    // the RTX 3060 then misses the 90 Hz frame budget (measured: 1.15 fell
    // back to 60 Hz with MSAA 4x).
    static const float scale = []
    {
        const char *env = std::getenv("GZ_OPENXR_RENDER_SCALE");
        const float value = env ? static_cast<float>(std::atof(env)) : 1.0f;
        return value >= 1.0f && value <= 2.0f ? value : 1.0f;
    }();
    return scale;
}

float FovOverscan()
{
    static const float overscan = []
    {
        const char *env = std::getenv("GZ_OPENXR_FOV_OVERSCAN");
        const float value = env ? static_cast<float>(std::atof(env)) : 0.15f;
        return value >= 0.0f && value <= 1.0f ? value : 0.15f;
    }();
    return overscan;
}
}

XRRuntime::~XRRuntime()
{
    Shutdown();
}

bool XRRuntime::Initialize()
{
    if (initialized_)
    {
        return true;
    }

    uint32_t extensionCount = 0;
    XrResult result = xrEnumerateInstanceExtensionProperties(
        nullptr, 0, &extensionCount, nullptr);

    if (XR_FAILED(result))
    {
        return Fail("Extension enumeration", result);
    }

    std::vector<XrExtensionProperties> extensions(
        extensionCount, {XR_TYPE_EXTENSION_PROPERTIES});

    result = xrEnumerateInstanceExtensionProperties(
        nullptr, extensionCount, &extensionCount, extensions.data());

    if (XR_FAILED(result))
    {
        return Fail("Extension properties", result);
    }

    const bool openGlSupported = std::any_of(
        extensions.begin(),
        extensions.end(),
        [](const XrExtensionProperties &extension)
        {
            return std::strcmp(
                extension.extensionName,
                XR_KHR_OPENGL_ENABLE_EXTENSION_NAME) == 0;
        });
    displayRefreshRateExtension_ = std::any_of(
        extensions.begin(), extensions.end(),
        [](const XrExtensionProperties &extension)
        {
            return std::strcmp(extension.extensionName,
                XR_FB_DISPLAY_REFRESH_RATE_EXTENSION_NAME) == 0;
        });
    metaTouchPlusExtension_ = std::any_of(
        extensions.begin(), extensions.end(),
        [](const XrExtensionProperties &extension)
        {
            return std::strcmp(extension.extensionName,
                "XR_META_touch_controller_plus") == 0;
        });

    if (!openGlSupported)
    {
        status_ = "OpenGL extension not supported";
        return false;
    }

    std::vector<const char *> enabledExtensions{
        XR_KHR_OPENGL_ENABLE_EXTENSION_NAME};
    if (displayRefreshRateExtension_)
        enabledExtensions.push_back(XR_FB_DISPLAY_REFRESH_RATE_EXTENSION_NAME);
    if (metaTouchPlusExtension_)
        enabledExtensions.push_back("XR_META_touch_controller_plus");

    XrInstanceCreateInfo createInfo{XR_TYPE_INSTANCE_CREATE_INFO};
    std::strncpy(
        createInfo.applicationInfo.applicationName,
        "GazeboOpenXR",
        XR_MAX_APPLICATION_NAME_SIZE - 1);
    createInfo.applicationInfo.applicationVersion = 1;
    createInfo.applicationInfo.apiVersion = XR_MAKE_VERSION(1, 0, 0);
    createInfo.enabledExtensionCount =
        static_cast<uint32_t>(enabledExtensions.size());
    createInfo.enabledExtensionNames = enabledExtensions.data();

    result = xrCreateInstance(&createInfo, &instance_);
    if (XR_FAILED(result))
    {
        return Fail("xrCreateInstance", result);
    }

    if (!input_.Initialize(instance_, metaTouchPlusExtension_))
    {
        status_ = std::string("XRInput initialization failed: ") +
            input_.LastError();
        Shutdown();
        return false;
    }

    XrInstanceProperties instanceProperties{
        XR_TYPE_INSTANCE_PROPERTIES
    };
    result = xrGetInstanceProperties(instance_, &instanceProperties);
    if (XR_FAILED(result))
    {
        return Fail("xrGetInstanceProperties", result);
    }

    XrSystemGetInfo systemInfo{XR_TYPE_SYSTEM_GET_INFO};
    systemInfo.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;

    result = xrGetSystem(instance_, &systemInfo, &systemId_);
    if (XR_FAILED(result))
    {
        return Fail("xrGetSystem", result);
    }

    XrSystemProperties systemProperties{XR_TYPE_SYSTEM_PROPERTIES};
    result = xrGetSystemProperties(
        instance_, systemId_, &systemProperties);
    if (XR_FAILED(result))
    {
        return Fail("xrGetSystemProperties", result);
    }

    uint32_t modeCount = 0;
    result = xrEnumerateEnvironmentBlendModes(
        instance_, systemId_, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,
        0, &modeCount, nullptr);
    if (XR_FAILED(result))
    {
        return Fail("Environment blend mode count", result);
    }
    if (!modeCount)
    {
        return Fail("Opaque environment blend mode unavailable",
                    XR_ERROR_ENVIRONMENT_BLEND_MODE_UNSUPPORTED);
    }
    std::vector<XrEnvironmentBlendMode> modes(modeCount);
    result = xrEnumerateEnvironmentBlendModes(
        instance_, systemId_, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,
        modeCount, &modeCount, modes.data());
    if (XR_FAILED(result))
    {
        return Fail("Environment blend mode enumeration", result);
    }
    if (modeCount > modes.size())
    {
        return Fail("Invalid environment blend mode count", XR_ERROR_SIZE_INSUFFICIENT);
    }
    modes.resize(modeCount);
    if (std::find(modes.begin(), modes.end(), XR_ENVIRONMENT_BLEND_MODE_OPAQUE) ==
        modes.end())
    {
        return Fail("Opaque environment blend mode unavailable",
                    XR_ERROR_ENVIRONMENT_BLEND_MODE_UNSUPPORTED);
    }

    PFN_xrGetOpenGLGraphicsRequirementsKHR getGraphicsRequirements =
        nullptr;
    result = xrGetInstanceProcAddr(
        instance_,
        "xrGetOpenGLGraphicsRequirementsKHR",
        reinterpret_cast<PFN_xrVoidFunction *>(
            &getGraphicsRequirements));

    if (XR_FAILED(result) || !getGraphicsRequirements)
    {
        return Fail(
            "OpenGL function lookup",
            XR_FAILED(result) ? result : XR_ERROR_FUNCTION_UNSUPPORTED);
    }

    XrGraphicsRequirementsOpenGLKHR requirements{
        XR_TYPE_GRAPHICS_REQUIREMENTS_OPENGL_KHR
    };
    result = getGraphicsRequirements(
        instance_, systemId_, &requirements);
    if (XR_FAILED(result))
    {
        return Fail("OpenGL graphics requirements", result);
    }

    std::ostringstream output;
    output << "Runtime: " << instanceProperties.runtimeName
           << "\nSystem: " << systemProperties.systemName
           << "\nOpenGL Extension: Supported"
           << "\nMinimum OpenGL: "
           << XR_VERSION_MAJOR(requirements.minApiVersionSupported)
           << "."
           << XR_VERSION_MINOR(requirements.minApiVersionSupported)
           << "\nMaximum Tested OpenGL: "
           << XR_VERSION_MAJOR(requirements.maxApiVersionSupported)
           << "."
           << XR_VERSION_MINOR(requirements.maxApiVersionSupported)
           << "\nOpenXR Runtime Ready";

    status_ = output.str();
    initialized_ = true;
    return true;
}

bool XRRuntime::ProbeGraphicsContext() const
{
    Display *display = glXGetCurrentDisplay();
    GLXContext context = glXGetCurrentContext();
    GLXDrawable drawable = glXGetCurrentDrawable();

    if (!display || !context || !drawable)
    {
        std::cout << "[XRRuntime] No current GLX context" << std::endl;
        return false;
    }

    std::cout << "[XRRuntime] GLX Context Ready\n"
              << "OpenGL Vendor: " << glGetString(GL_VENDOR)
              << "\nOpenGL Renderer: " << glGetString(GL_RENDERER)
              << "\nOpenGL Version: " << glGetString(GL_VERSION)
              << std::endl;

    return true;
}

bool XRRuntime::CreateSessionFromCurrentContext()
{
    if (session_ != XR_NULL_HANDLE)
    {
        return true;
    }

    if (!initialized_)
    {
        status_ = "OpenXR runtime is not initialized";
        return false;
    }

    if (!ProbeGraphicsContext())
    {
        status_ = "No current GLX context in render event";
        return false;
    }

    Display *display = glXGetCurrentDisplay();
    GLXContext context = glXGetCurrentContext();
    GLXDrawable drawable = glXGetCurrentDrawable();
    int configId = 0;
    int screen = 0;

    if (glXQueryContext(display, context, GLX_FBCONFIG_ID, &configId) != 0 ||
        glXQueryContext(display, context, GLX_SCREEN, &screen) != 0)
    {
        status_ = "GLX context query failed";
        return false;
    }

    const int attributes[] = {GLX_FBCONFIG_ID, configId, None};
    int configCount = 0;
    GLXFBConfig *configs = glXChooseFBConfig(
        display, screen, attributes, &configCount);

    if (!configs || configCount == 0)
    {
        if (configs)
        {
            XFree(configs);
        }

        status_ = "GLX FBConfig not found";
        return false;
    }

    const GLXFBConfig config = configs[0];
    XFree(configs);

    int visualId = 0;
    if (glXGetFBConfigAttrib(
            display, config, GLX_VISUAL_ID, &visualId) != 0 ||
        visualId == 0)
    {
        status_ = "GLX Visual ID unavailable";
        return false;
    }

    XrGraphicsBindingOpenGLXlibKHR binding{
        XR_TYPE_GRAPHICS_BINDING_OPENGL_XLIB_KHR
    };
    binding.xDisplay = display;
    binding.visualid = visualId;
    binding.glxFBConfig = config;
    binding.glxDrawable = drawable;
    binding.glxContext = context;

    XrSessionCreateInfo createInfo{XR_TYPE_SESSION_CREATE_INFO};
    createInfo.next = &binding;
    createInfo.systemId = systemId_;

    XrResult result = xrCreateSession(instance_, &createInfo, &session_);
    if (XR_FAILED(result))
    {
        session_ = XR_NULL_HANDLE;
        return Fail("xrCreateSession", result);
    }

    if (!input_.AttachSession(session_))
    {
        status_ = std::string("XRInput session attachment failed: ") +
            input_.LastError();
        DestroySession();
        return false;
    }
    sessionContext_ = context;

    XrReferenceSpaceCreateInfo spaceInfo{
        XR_TYPE_REFERENCE_SPACE_CREATE_INFO
    };
    spaceInfo.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_LOCAL;
    spaceInfo.poseInReferenceSpace.orientation.w = 1.0f;

    result = xrCreateReferenceSpace(session_, &spaceInfo, &localSpace_);
    if (XR_FAILED(result))
    {
        DestroySession();
        return Fail("Reference space creation", result);
    }

    // Head-locked space for the HUD dashboard.
    spaceInfo.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_VIEW;
    result = xrCreateReferenceSpace(session_, &spaceInfo, &viewSpace_);
    if (XR_FAILED(result))
    {
        DestroySession();
        return Fail("View space creation", result);
    }

    status_ = "OpenXR Session Created Successfully";
    std::cout << "[XRRuntime] " << status_ << std::endl;
    return true;
}

void XRRuntime::DisableVsync()
{
    // The VR loop runs on the Gazebo GUI render event, which is paced by the
    // GUI window's vsync (60 Hz on this monitor). xrWaitFrame already paces
    // the loop to the headset, so the window must not hold it back.
    // Qt sets the interval again on every makeCurrent, so this runs each
    // frame, after makeCurrent and before the window swap.
    // GZ_OPENXR_VSYNC=1 keeps the window's own setting.
    static const bool keep = std::getenv("GZ_OPENXR_VSYNC") != nullptr;
    if (keep)
        return;
    // The render event runs on an offscreen surface; the swap that paces it
    // belongs to the GUI window, which the plugin reports.
    Display *display = glXGetCurrentDisplay();
    const GLXDrawable drawable =
        windowDrawable_ ? windowDrawable_ : glXGetCurrentDrawable();
    if (!display || !drawable)
        return;
    using SwapIntervalFn = void (*)(Display *, GLXDrawable, int);
    const auto swapInterval = reinterpret_cast<SwapIntervalFn>(
        glXGetProcAddressARB(
            reinterpret_cast<const GLubyte *>("glXSwapIntervalEXT")));
    if (!swapInterval)
        return;
    swapInterval(display, drawable, 0);
    if (!vsyncDisabledReported_)
    {
        vsyncDisabledReported_ = true;
        std::cout << "[XRRuntime] GUI window vsync disabled so the VR loop "
                     "can run at the headset refresh rate" << std::endl;
    }
}

void XRRuntime::RequestPreferredRefreshRate()
{
    if (!displayRefreshRateExtension_ || session_ == XR_NULL_HANDLE)
        return;
    PFN_xrEnumerateDisplayRefreshRatesFB enumerateRates = nullptr;
    PFN_xrRequestDisplayRefreshRateFB requestRate = nullptr;
    xrGetInstanceProcAddr(instance_, "xrEnumerateDisplayRefreshRatesFB",
        reinterpret_cast<PFN_xrVoidFunction *>(&enumerateRates));
    xrGetInstanceProcAddr(instance_, "xrRequestDisplayRefreshRateFB",
        reinterpret_cast<PFN_xrVoidFunction *>(&requestRate));
    if (!enumerateRates || !requestRate)
        return;

    uint32_t rateCount = 0;
    XrResult result = enumerateRates(session_, 0, &rateCount, nullptr);
    std::vector<float> rates(rateCount);
    if (XR_SUCCEEDED(result) && rateCount > 0)
        result = enumerateRates(session_, rateCount, &rateCount, rates.data());
    std::cout << "[XRRuntime] Supported display refresh rates:";
    for (const float rate : rates)
        std::cout << ' ' << rate;
    std::cout << std::endl;

    // GZ_OPENXR_REFRESH_HZ overrides the 90 Hz default (e.g. to test 72 Hz
    // when the Gazebo GUI cannot render fast enough).
    float preferred = 90.0f;
    if (const char *env = std::getenv("GZ_OPENXR_REFRESH_HZ"))
    {
        const float value = static_cast<float>(std::atof(env));
        if (value > 0.0f)
            preferred = value;
    }
    const auto rate90 = std::find_if(rates.begin(), rates.end(),
        [preferred](float rate) { return std::abs(rate - preferred) < 0.1f; });
    if (XR_SUCCEEDED(result) && rate90 != rates.end())
    {
        result = requestRate(session_, *rate90);
        std::cout << "[XRRuntime] " << preferred << " Hz refresh request "
                  << (XR_SUCCEEDED(result) ? "accepted" : "rejected")
                  << std::endl;
    }
    else
    {
        std::cout << "[XRRuntime] Runtime does not advertise " << preferred
                  << " Hz; keeping its selected refresh rate" << std::endl;
    }
}

bool XRRuntime::PollEvents()
{
    if (instance_ == XR_NULL_HANDLE)
    {
        return false;
    }

    XrEventDataBuffer event{XR_TYPE_EVENT_DATA_BUFFER};
    while (true)
    {
        event = {};
        event.type = XR_TYPE_EVENT_DATA_BUFFER;

        XrResult result = xrPollEvent(instance_, &event);
        if (result == XR_EVENT_UNAVAILABLE)
        {
            break;
        }

        if (XR_FAILED(result))
        {
            status_ = "xrPollEvent failed: " +
                std::to_string(static_cast<int>(result));
            return false;
        }

        if (event.type == XR_TYPE_EVENT_DATA_INSTANCE_LOSS_PENDING)
        {
            status_ = "OpenXR instance loss pending";
            Shutdown();
            return false;
        }

        if (displayRefreshRateExtension_ &&
            event.type == XR_TYPE_EVENT_DATA_DISPLAY_REFRESH_RATE_CHANGED_FB)
        {
            const auto *rateEvent =
                reinterpret_cast<const XrEventDataDisplayRefreshRateChangedFB *>(
                    &event);
            std::cout << "[XRRuntime] Display refresh changed "
                      << rateEvent->fromDisplayRefreshRate << " -> "
                      << rateEvent->toDisplayRefreshRate << " Hz"
                      << std::endl;
            continue;
        }

        if (event.type == XR_TYPE_EVENT_DATA_INTERACTION_PROFILE_CHANGED)
        {
            const auto *profileEvent =
                reinterpret_cast<const XrEventDataInteractionProfileChanged *>(
                    &event);
            if (profileEvent->session == session_)
                input_.LogCurrentInteractionProfiles();
            continue;
        }

        if (event.type != XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED)
        {
            continue;
        }

        const auto *stateEvent =
            reinterpret_cast<const XrEventDataSessionStateChanged *>(
                &event);
        if (stateEvent->session != session_)
        {
            continue;
        }

        sessionState_ = stateEvent->state;
        std::cout << "[XRRuntime] Session state: "
                  << static_cast<int>(sessionState_) << std::endl;

        switch (sessionState_)
        {
            case XR_SESSION_STATE_READY:
            {
                XrSessionBeginInfo beginInfo{
                    XR_TYPE_SESSION_BEGIN_INFO
                };
                beginInfo.primaryViewConfigurationType =
                    XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;

                result = xrBeginSession(session_, &beginInfo);
                if (XR_FAILED(result))
                {
                    status_ = "xrBeginSession failed: " +
                        std::to_string(static_cast<int>(result));
                    return false;
                }

                sessionRunning_ = true;
                frameCount_ = 0;
                RequestPreferredRefreshRate();
                std::cout << "[XRRuntime] Session started" << std::endl;
                break;
            }

            case XR_SESSION_STATE_STOPPING:
                if (sessionRunning_)
                {
                    result = xrEndSession(session_);
                    if (XR_FAILED(result))
                    {
                        status_ = "xrEndSession failed: " +
                            std::to_string(static_cast<int>(result));
                        return false;
                    }
                }

                sessionRunning_ = false;
                std::cout << "[XRRuntime] Session ended" << std::endl;
                break;

            case XR_SESSION_STATE_EXITING:
            case XR_SESSION_STATE_LOSS_PENDING:
                DestroySession();
                status_ = "OpenXR session closed";
                return true;

            default:
                break;
        }
    }

    if (exitRequested_ &&
        sessionState_ == XR_SESSION_STATE_IDLE &&
        !sessionRunning_)
    {
        DestroySession();
        status_ = "OpenXR Session Stopped";
    }

    return true;
}

bool XRRuntime::RequestStop()
{
    if (session_ == XR_NULL_HANDLE)
    {
        return true;
    }

    if (exitRequested_)
    {
        return true;
    }

    if (!sessionRunning_)
    {
        DestroySession();
        return true;
    }

    const XrResult result = xrRequestExitSession(session_);
    if (XR_FAILED(result))
    {
        status_ = "xrRequestExitSession failed: " +
            std::to_string(static_cast<int>(result));
        return false;
    }

    exitRequested_ = true;
    return true;
}

bool XRRuntime::BeginXRFrame()
{
    const auto beginStarted = std::chrono::steady_clock::now();
    if (frameWindowStart_.time_since_epoch().count() == 0)
        frameWindowStart_ = beginStarted;
    if (!sessionRunning_ || session_ == XR_NULL_HANDLE || frameBegun_)
    {
        status_ = frameBegun_ ? "BeginXRFrame called before ending prior frame"
                              : "OpenXR session is not running";
        return false;
    }
    XrFrameWaitInfo waitInfo{XR_TYPE_FRAME_WAIT_INFO};
    activeFrameState_ = {XR_TYPE_FRAME_STATE};
    XrResult result = xrWaitFrame(session_, &waitInfo, &activeFrameState_);
    if (XR_FAILED(result))
    {
        status_ = "xrWaitFrame failed: " +
            std::to_string(static_cast<int>(result));
        return false;
    }

    XrFrameBeginInfo beginInfo{XR_TYPE_FRAME_BEGIN_INFO};
    result = xrBeginFrame(session_, &beginInfo);
    if (XR_FAILED(result))
    {
        status_ = "xrBeginFrame failed: " +
            std::to_string(static_cast<int>(result));
        return false;
    }
    frameBegun_ = true;
    DisableVsync();
    frameShouldRender_ = activeFrameState_.shouldRender;
    frameHasViews_ = false;
    frameSucceeded_ = true;
    lastCameraRenderCpuMs_ = 0.0;
    activeViews_[0] = {XR_TYPE_VIEW};
    activeViews_[1] = {XR_TYPE_VIEW};

    if (frameShouldRender_ && localSpace_ != XR_NULL_HANDLE &&
        !input_.Update(localSpace_, activeFrameState_.predictedDisplayTime))
    {
        std::cerr << "[XRRuntime] Controller diagnostic failed: "
                  << input_.LastError() << std::endl;
    }

    if (frameShouldRender_ && swapchainsReady_ && !framePreparationFailed_)
    {
        waitingForCameraReported_ = false;
        const auto location = LocateStereoViews(
            activeFrameState_.predictedDisplayTime, activeViews_);
        if (location == ViewLocationResult::Error)
        {
            frameSucceeded_ = false;
        }
        else if (location == ViewLocationResult::TrackingUnavailable)
        {
            if (!trackingUnavailable_)
                std::cerr << "[XRRuntime] Tracking unavailable; projection skipped"
                          << std::endl;
            trackingUnavailable_ = true;
        }
        else
        {
            trackingUnavailable_ = false;
            frameHasViews_ = true;
            // Render slightly wider than the display FOV so the compositor's
            // reprojection (head turns between frames) shows image instead of
            // black edges. GZ_OPENXR_FOV_OVERSCAN=0 disables it.
            const float scale = 1.0f + FovOverscan();
            for (auto &view : activeViews_)
            {
                view.fov.angleLeft = std::atan(std::tan(view.fov.angleLeft) * scale);
                view.fov.angleRight = std::atan(std::tan(view.fov.angleRight) * scale);
                view.fov.angleUp = std::atan(std::tan(view.fov.angleUp) * scale);
                view.fov.angleDown = std::atan(std::tan(view.fov.angleDown) * scale);
            }
            if (trackedViewsObserver_)
            {
                const auto cameraStarted = std::chrono::steady_clock::now();
                const bool cameraUpdated = trackedViewsObserver_(
                    activeViews_[0], activeViews_[1]);
                lastCameraRenderCpuMs_ = std::chrono::duration<double,
                    std::milli>(std::chrono::steady_clock::now() -
                                cameraStarted).count();
                if (!cameraUpdated)
                {
                    status_ = "Gazebo tracked camera update failed";
                    frameSucceeded_ = false;
                }
            }
        }
        if (!frameSucceeded_)
        {
            framePreparationFailed_ = true;
            std::cerr << "[XRRuntime] Frame preparation failed: "
                      << status_ << std::endl;
        }
    }
    lastBeginCpuMs_ = std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - beginStarted).count();
    return true;
}

bool XRRuntime::EndXRFrame(uint32_t leftTexture, uint32_t rightTexture)
{
    if (!frameBegun_ || session_ == XR_NULL_HANDLE)
    {
        status_ = "EndXRFrame called without a begun frame";
        return false;
    }
    XrCompositionLayerProjectionView projectionViews[2]{
        {XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW},
        {XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW}};
    XrCompositionLayerProjection projection{XR_TYPE_COMPOSITION_LAYER_PROJECTION};
    XrCompositionLayerQuad dashboard{XR_TYPE_COMPOSITION_LAYER_QUAD};
    const XrCompositionLayerBaseHeader *layers[2]{};
    uint32_t layerCount = 0;
    if (frameShouldRender_ && frameHasViews_ && !framePreparationFailed_ &&
        leftTexture && rightTexture)
    {
        frameSucceeded_ = CopyStereoFrame(leftTexture, rightTexture);
        if (frameSucceeded_)
        {
            if (!stereoFrameCopied_)
            {
                stereoFrameCopied_ = true;
                std::cout << "[XRRuntime] Stereo swapchain copy SUCCESS"
                          << std::endl;
            }
            for (std::size_t eye = 0; eye < 2; ++eye)
            {
                projectionViews[eye].pose = activeViews_[eye].pose;
                projectionViews[eye].fov = activeViews_[eye].fov;
                projectionViews[eye].subImage.swapchain = eyeSwapchains_[eye].handle;
                projectionViews[eye].subImage.imageRect.offset = {0, 0};
                projectionViews[eye].subImage.imageRect.extent = {
                    static_cast<int32_t>(eyeSwapchains_[eye].width),
                    static_cast<int32_t>(eyeSwapchains_[eye].height)};
                projectionViews[eye].subImage.imageArrayIndex = 0;
            }
            projection.space = localSpace_;
            projection.viewCount = 2;
            projection.views = projectionViews;
            layers[0] = reinterpret_cast<const XrCompositionLayerBaseHeader *>(
                &projection);
            layerCount = 1;

            // The dashboard goes on top of the world, in front of the eyes.
            if (dashboardMode_ != DashboardMode::Off && dashboardLayer_.Ready())
            {
                bool placed = false;
                if (dashboardMode_ == DashboardMode::Wrist)
                {
                    // Above the left controller, tilted towards the face.
                    const XrSpace grip = input_.GripSpace(0);
                    if (grip != XR_NULL_HANDLE && input_.Hand(0).gripValid)
                    {
                        XrPosef pose{};
                        pose.orientation = {-0.1736f, 0.0f, 0.0f, 0.9848f};
                        pose.position = {0.0f, 0.14f, 0.0f};
                        dashboard = dashboardLayer_.Layer(grip, pose,
                                                          {0.32f, 0.20f});
                        placed = true;
                    }
                }
                else if (viewSpace_ != XR_NULL_HANDLE)
                {
                    XrPosef pose{};
                    pose.orientation.w = 1.0f;
                    pose.position = {-0.05f, -0.22f, -0.8f};
                    dashboard = dashboardLayer_.Layer(viewSpace_, pose,
                                                      {0.50f, 0.3125f});
                    placed = true;
                }
                if (placed)
                {
                    layers[layerCount++] =
                        reinterpret_cast<const XrCompositionLayerBaseHeader *>(
                            &dashboard);
                }
            }
        }
        if (!frameSucceeded_)
        {
            framePreparationFailed_ = true;
            std::cerr << "[XRRuntime] Frame preparation failed: "
                      << status_ << std::endl;
        }
    }
    else if (frameShouldRender_ && swapchainsReady_ &&
             !framePreparationFailed_ && !waitingForCameraReported_)
    {
        std::cerr << "[XRRuntime] Waiting for validated stereo camera textures"
                  << std::endl;
        waitingForCameraReported_ = true;
    }

    XrFrameEndInfo endInfo{XR_TYPE_FRAME_END_INFO};
    endInfo.displayTime = activeFrameState_.predictedDisplayTime;
    endInfo.environmentBlendMode = XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
    endInfo.layerCount = layerCount;
    endInfo.layers = layerCount ? layers : nullptr;

    XrResult result = xrEndFrame(session_, &endInfo);
    frameBegun_ = false;
    if (XR_FAILED(result))
    {
        if (!frameSucceeded_)
        {
            status_ += "\n";
        }
        else
        {
            status_.clear();
        }
        status_ += "xrEndFrame failed: " +
            std::to_string(static_cast<int>(result));
        return false;
    }

    if (layerCount && !projectionLayerSubmitted_)
    {
        projectionLayerSubmitted_ = true;
        std::cout << "[XRRuntime] Stereo projection layer submitted" << std::endl;
    }
    ++frameCount_;
    if (frameCount_ % 120 == 0)
    {
        const auto now = std::chrono::steady_clock::now();
        const double seconds = frameWindowStart_.time_since_epoch().count() == 0
            ? 0.0
            : std::chrono::duration<double>(now - frameWindowStart_).count();
        const double appHz = seconds > 0.0 ? 120.0 / seconds : 0.0;
        frameWindowStart_ = now;
        const double targetHz = activeFrameState_.predictedDisplayPeriod > 0
            ? 1e9 / static_cast<double>(activeFrameState_.predictedDisplayPeriod)
            : 0.0;
        lastAppHz_ = appHz;
        lastBudgetMs_ = targetHz > 0.0 ? 1000.0 / targetHz : 0.0;
        std::cout << "[XRRuntime] Frame: " << frameCount_
                  << " | shouldRender: " << activeFrameState_.shouldRender
                  << " | appHz: " << appHz
                  << " | predictedHz: " << targetHz
                  << " | Begin total ms: " << lastBeginCpuMs_
                  << " | Camera CPU ms: " << lastCameraRenderCpuMs_
                  << " | predictedDisplayTime: "
                  << activeFrameState_.predictedDisplayTime
                  << " | Submitted layers: " << layerCount
                  << std::endl;
    }

    return frameSucceeded_;
}

bool XRRuntime::UpdateDashboardImage(const uint8_t *rgba, uint32_t width,
                                     uint32_t height)
{
    if (session_ == XR_NULL_HANDLE || !colorFormat_ || !rgba || !width ||
        !height)
        return false;
    if (!dashboardLayer_.Created() &&
        !dashboardLayer_.Create(session_, colorFormat_, width, height))
        return false;
    if (dashboardLayer_.Width() != width || dashboardLayer_.Height() != height)
        return false;
    return dashboardLayer_.Upload(rgba);
}

XRRuntime::FrameStats XRRuntime::GetFrameStats() const
{
    return {lastAppHz_, lastBeginCpuMs_, lastBudgetMs_};
}

bool XRRuntime::RenderFrame(uint32_t leftTexture, uint32_t rightTexture)
{
    return BeginXRFrame() && EndXRFrame(leftTexture, rightTexture);
}

XRRuntime::ViewLocationResult XRRuntime::LocateStereoViews(
    XrTime displayTime, XrView (&views)[2])
{
    if (session_ == XR_NULL_HANDLE || localSpace_ == XR_NULL_HANDLE)
    {
        status_ = "Session or local reference space is not ready";
        return ViewLocationResult::Error;
    }
    XrViewLocateInfo info{XR_TYPE_VIEW_LOCATE_INFO};
    info.viewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
    info.displayTime = displayTime;
    info.space = localSpace_;
    XrViewState state{XR_TYPE_VIEW_STATE};
    uint32_t count = 0;

    const XrResult result = xrLocateViews(session_, &info, &state, 2, &count, views);

    if (XR_FAILED(result))
    {
        status_ = "xrLocateViews failed: " +
            std::to_string(static_cast<int>(result));
        return ViewLocationResult::Error;
    }
    if (count != 2)
    {
        status_ = "Unexpected OpenXR view count: " + std::to_string(count);
        return ViewLocationResult::Error;
    }



    constexpr XrViewStateFlags required = XR_VIEW_STATE_POSITION_VALID_BIT |
        XR_VIEW_STATE_ORIENTATION_VALID_BIT;

    if ((state.viewStateFlags & required) != required)
    {
        return ViewLocationResult::TrackingUnavailable;
    }

    // AKM ADD
    if (calibrationPoseObserver_)
    {
        // Stereo eye midpoint gives approximate HMD center position.
        // Use left eye orientation; typically the two view orientations coincide.
        XrPosef head = views[0].pose;
        head.position.x = 0.5f * (views[0].pose.position.x + views[1].pose.position.x);
        head.position.y = 0.5f * (views[0].pose.position.y + views[1].pose.position.y);
        head.position.z = 0.5f * (views[0].pose.position.z + views[1].pose.position.z);
        calibrationPoseObserver_(head);
    }
    // AKM END


    // AKM ADD
    // STEP 32B: The existing non-invasive pose conversion diagnostic.
    // STEP 32C: Feed validated converted poses to Gazebo cameras only after
    // RenderFrame has been split into prepare/render/submit phases.
    // STEP 32: Convert OpenXR poses to Gazebo poses
    // Diagnostic only. Do not move Gazebo cameras yet.
    if (frameCount_ % 120 == 0)
    {
        for (int eye = 0; eye < 2; ++eye)
        {
            const XrPosef &xrPose = views[eye].pose;

            const gz::math::Pose3d gazeboPose =
                XRPoseConverter::Convert(xrPose);

            const auto &p = gazeboPose.Pos();
            const auto &q = gazeboPose.Rot();

            // AKM ADD
            const auto rpy = gazeboPose.Rot().Euler();

            constexpr double radToDeg =
                180.0 / 3.14159265358979323846;
            
            std::cout << " ========================= RPY =========================" << std::endl;
            std::cout
                << "[XRTracking] Eye " << eye
                << "  | Roll: "  << rpy.X() * radToDeg
                << "° | Pitch: " << rpy.Y() * radToDeg
                << "° | Yaw: "   << rpy.Z() * radToDeg
                << "°"
                << std::endl;
            // AKM END

            std::cout << " ========================= Position ====================" << std::endl;
            std::cout
                << "[XRTracking] Eye " << eye
                << " | Gazebo Position: "
                << p.X() << ", "
                << p.Y() << ", "
                << p.Z() << std::endl;
         
            // std::cout
            //     << "[XRTracking] Eye " << eye
            //     << " | Gazebo Position: "
            //     << p.X() << ", "
            //     << p.Y() << ", "
            //     << p.Z()
            //     << " | Quaternion (wxyz): "
            //     << q.W() << ", "
            //     << q.X() << ", "
            //     << q.Y() << ", "
            //     << q.Z()
            //     << std::endl;
        }
    }

    // AKM END


    if ((frameCount_ + 1) % 120 == 0)
    {
        for (std::size_t eye = 0; eye < 2; ++eye)
        {
            const auto &position = views[eye].pose.position;
            std::cout << "[XRRuntime] View " << eye << " | Position: "
                      << position.x << ", " << position.y << ", "
                      << position.z << std::endl;
        }
    }
    return ViewLocationResult::Ready;
}

bool XRRuntime::TestSwapchainImageCycle()
{
    return ProcessSwapchainImages(nullptr);
}

bool XRRuntime::CopyStereoFrame(uint32_t leftTexture, uint32_t rightTexture)
{
    if (!sessionContext_ || glXGetCurrentContext() != sessionContext_)
    {
        status_ = "OpenXR session GLX context is not current";
        return false;
    }
    const uint32_t sourceTextures[] = {leftTexture, rightTexture};
    return ProcessSwapchainImages(sourceTextures);
}

bool XRRuntime::ProcessSwapchainImages(const uint32_t *sourceTextures)
{
    if (eyeSwapchains_.size() != 2)
    {
        status_ = "Expected two ready eye swapchains";
        return false;
    }

    for (std::size_t eye = 0; eye < eyeSwapchains_.size(); ++eye)
    {
        const auto &swapchain = eyeSwapchains_[eye];
        XrSwapchainImageAcquireInfo acquireInfo{
            XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
        uint32_t imageIndex = 0;
        XrResult result = xrAcquireSwapchainImage(
            swapchain.handle, &acquireInfo, &imageIndex);
        if (XR_FAILED(result))
        {
            status_ = "xrAcquireSwapchainImage failed for eye " +
                std::to_string(eye) + ": " +
                std::to_string(static_cast<int>(result));
            return false;
        }

        XrSwapchainImageWaitInfo waitInfo{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
        waitInfo.timeout = XR_INFINITE_DURATION;
        result = xrWaitSwapchainImage(swapchain.handle, &waitInfo);
        if (result != XR_SUCCESS)
        {
            status_ = "xrWaitSwapchainImage failed for eye " +
                std::to_string(eye) + ": " +
                std::to_string(static_cast<int>(result));
            return false;
        }

        const bool validIndex = imageIndex < swapchain.textureIds.size();
        bool copied = validIndex;
        if (!validIndex)
        {
            status_ = "Invalid acquired image index for eye " +
                std::to_string(eye) + ": " + std::to_string(imageIndex);
        }
        else if (sourceTextures)
        {
            copied = texture_blit::BlitTexture(
                sourceTextures[eye], swapchain.textureIds[imageIndex]);
            if (!copied)
            {
                status_ = "OpenGL framebuffer copy failed for eye " +
                    std::to_string(eye);
            }
            else if ((frameCount_ + 1) % 120 == 0)
            {
                std::cout << "[XRRuntime] Eye " << eye << " | Source texture: "
                          << sourceTextures[eye] << " | XR texture: "
                          << swapchain.textureIds[imageIndex]
                          << " | Copy SUCCESS" << std::endl;
            }
        }
        else if ((frameCount_ + 1) % 120 == 0)
        {
            std::cout << "[XRRuntime] Eye " << eye << " acquired image "
                      << imageIndex << " | Texture ID: "
                      << swapchain.textureIds[imageIndex] << std::endl;
        }

        XrSwapchainImageReleaseInfo releaseInfo{
            XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
        result = xrReleaseSwapchainImage(swapchain.handle, &releaseInfo);
        if (XR_FAILED(result))
        {
            if (!copied)
            {
                status_ += "\n";
            }
            else
            {
                status_.clear();
            }
            status_ += "xrReleaseSwapchainImage failed for eye " +
                std::to_string(eye) + ": " +
                std::to_string(static_cast<int>(result));
            return false;
        }
        if (!copied)
        {
            return false;
        }
    }
    return true;
}

bool XRRuntime::QueryStereoViews(
    std::vector<XrViewConfigurationView> &views)
{
    if (instance_ == XR_NULL_HANDLE ||
        systemId_ == XR_NULL_SYSTEM_ID ||
        session_ == XR_NULL_HANDLE)
    {
        status_ = "OpenXR session is not ready for view inspection";
        return false;
    }

    constexpr XrViewConfigurationType viewType =
        XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
    uint32_t count = 0;
    XrResult result = xrEnumerateViewConfigurationViews(
        instance_, systemId_, viewType, 0, &count, nullptr);
    if (XR_FAILED(result) || count == 0)
    {
        status_ = XR_FAILED(result)
            ? "View configuration enumeration failed: " +
                std::to_string(static_cast<int>(result))
            : "No stereo view configurations available";
        return false;
    }

    views.assign(count, {XR_TYPE_VIEW_CONFIGURATION_VIEW});
    result = xrEnumerateViewConfigurationViews(
        instance_, systemId_, viewType, count, &count, views.data());
    if (XR_FAILED(result))
    {
        status_ = "Unable to read view configurations: " +
            std::to_string(static_cast<int>(result));
        return false;
    }
    if (count == 0 || count > views.size())
    {
        status_ = "Invalid stereo view configuration count";
        return false;
    }
    views.resize(count);
    return true;
}

bool XRRuntime::QuerySwapchainFormats(std::vector<int64_t> &formats)
{
    uint32_t formatCount = 0;
    XrResult result = xrEnumerateSwapchainFormats(
        session_, 0, &formatCount, nullptr);
    if (XR_FAILED(result) || formatCount == 0)
    {
        status_ = XR_FAILED(result)
            ? "Swapchain format enumeration failed: " +
                std::to_string(static_cast<int>(result))
            : "No swapchain formats available";
        return false;
    }

    formats.resize(formatCount);
    result = xrEnumerateSwapchainFormats(
        session_, formatCount, &formatCount, formats.data());
    if (XR_FAILED(result))
    {
        status_ = "Unable to read swapchain formats: " +
            std::to_string(static_cast<int>(result));
        return false;
    }
    if (formatCount == 0 || formatCount > formats.size())
    {
        status_ = "Invalid swapchain format count";
        return false;
    }
    formats.resize(formatCount);
    return true;
}

bool XRRuntime::InspectViewConfiguration()
{
    if (viewConfigurationInspected_)
    {
        return true;
    }

    std::vector<XrViewConfigurationView> views;
    if (!QueryStereoViews(views))
    {
        return false;
    }

    std::cout << "[XRRuntime] View count: " << views.size() << std::endl;
    for (std::size_t i = 0; i < views.size(); ++i)
    {
        const auto &view = views[i];
        std::cout << "[XRRuntime] Eye " << i
                  << " | Recommended: "
                  << view.recommendedImageRectWidth << "x"
                  << view.recommendedImageRectHeight
                  << " | Maximum: "
                  << view.maxImageRectWidth << "x"
                  << view.maxImageRectHeight
                  << " | Recommended samples: "
                  << view.recommendedSwapchainSampleCount
                  << std::endl;
    }

    std::vector<int64_t> formats;
    if (!QuerySwapchainFormats(formats))
    {
        return false;
    }

    std::cout << "[XRRuntime] Supported OpenGL formats:" << std::endl;
    for (const auto format : formats)
    {
        std::cout << "  0x" << std::hex << format << std::dec
                  << std::endl;
    }

    viewConfigurationInspected_ = true;
    return true;
}

bool XRRuntime::CreateColorSwapchains()
{
    if (swapchainsReady_)
    {
        return true;
    }

    std::vector<XrViewConfigurationView> views;
    if (!QueryStereoViews(views))
    {
        return false;
    }
    if (views.size() != 2)
    {
        status_ = "Expected two stereo views, got " +
            std::to_string(views.size());
        return false;
    }

    std::vector<int64_t> formats;
    if (!QuerySwapchainFormats(formats))
    {
        return false;
    }
    constexpr int64_t srgb8Alpha8 = 0x8c43;
    constexpr int64_t rgba8 = 0x8058;
    const auto supported = [&](int64_t format)
    {
        return std::find(formats.begin(), formats.end(), format) != formats.end();
    };
    const int64_t selectedFormat =
        supported(srgb8Alpha8) ? srgb8Alpha8 : (supported(rgba8) ? rgba8 : 0);
    if (!selectedFormat)
    {
        status_ = "No compatible RGBA swapchain format";
        return false;
    }
    colorFormat_ = selectedFormat;

    eyeSwapchains_.reserve(views.size());
    for (std::size_t eye = 0; eye < views.size(); ++eye)
    {
        const auto &view = views[eye];
        if (!view.recommendedImageRectWidth ||
            !view.recommendedImageRectHeight ||
            !view.recommendedSwapchainSampleCount ||
            view.recommendedImageRectWidth >
                static_cast<uint32_t>(std::numeric_limits<int32_t>::max()) ||
            view.recommendedImageRectHeight >
                static_cast<uint32_t>(std::numeric_limits<int32_t>::max()))
        {
            status_ = "Invalid recommended swapchain dimensions or sample count";
            DestroyColorSwapchains();
            return false;
        }

        eyeSwapchains_.emplace_back();
        auto &swapchain = eyeSwapchains_.back();
        // Optional supersampling: GZ_OPENXR_RENDER_SCALE (default 1 = the
        // runtime recommendation, capped at the runtime maximum).
        const float scale = RenderScale();
        const auto scaled = [scale](uint32_t recommended, uint32_t maximum)
        {
            uint32_t value = static_cast<uint32_t>(recommended * scale + 0.5f);
            if (maximum)
                value = std::min(value, maximum);
            return std::max(value, recommended);
        };
        swapchain.width = scaled(view.recommendedImageRectWidth,
                                 view.maxImageRectWidth);
        swapchain.height = scaled(view.recommendedImageRectHeight,
                                  view.maxImageRectHeight);

        XrSwapchainCreateInfo createInfo{XR_TYPE_SWAPCHAIN_CREATE_INFO};
        createInfo.usageFlags = XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT;
        createInfo.format = selectedFormat;
        createInfo.sampleCount = 1;
        createInfo.width = swapchain.width;
        createInfo.height = swapchain.height;
        createInfo.faceCount = 1;
        createInfo.arraySize = 1;
        createInfo.mipCount = 1;

        XrResult result = xrCreateSwapchain(
            session_, &createInfo, &swapchain.handle);
        if (XR_FAILED(result))
        {
            status_ = "xrCreateSwapchain failed: " +
                std::to_string(static_cast<int>(result));
            DestroyColorSwapchains();
            return false;
        }

        uint32_t imageCount = 0;
        result = xrEnumerateSwapchainImages(
            swapchain.handle, 0, &imageCount, nullptr);
        if (XR_FAILED(result) || imageCount == 0)
        {
            status_ = XR_FAILED(result)
                ? "Swapchain image count failed: " +
                    std::to_string(static_cast<int>(result))
                : "Swapchain has no images";
            DestroyColorSwapchains();
            return false;
        }

        std::vector<XrSwapchainImageOpenGLKHR> images(
            imageCount, {XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_KHR});
        result = xrEnumerateSwapchainImages(
            swapchain.handle, imageCount, &imageCount,
            reinterpret_cast<XrSwapchainImageBaseHeader *>(images.data()));
        if (XR_FAILED(result))
        {
            status_ = "Swapchain image enumeration failed: " +
                std::to_string(static_cast<int>(result));
            DestroyColorSwapchains();
            return false;
        }
        if (imageCount == 0 || imageCount > images.size())
        {
            status_ = "Invalid swapchain image count";
            DestroyColorSwapchains();
            return false;
        }

        swapchain.textureIds.reserve(imageCount);
        std::cout << "[XRRuntime] Eye " << eye << " | Resolution: "
                  << swapchain.width << "x" << swapchain.height
                  << " | Image count: " << imageCount << " | Format: 0x"
                  << std::hex << selectedFormat << std::dec << std::endl;
        for (uint32_t i = 0; i < imageCount; ++i)
        {
            swapchain.textureIds.push_back(images[i].image);
            std::cout << "  Image[" << i << "] GL Texture ID: "
                      << images[i].image << std::endl;
        }
    }

    swapchainsReady_ = true;
    std::cout << "[XRRuntime] Stereo Swapchains Ready" << std::endl;
    return true;
}

bool XRRuntime::AreColorSwapchainsReady() const
{
    return swapchainsReady_;
}

bool XRRuntime::HasCopiedStereoFrame() const
{
    return stereoFrameCopied_;
}

bool XRRuntime::HasSubmittedProjectionLayer() const
{
    return projectionLayerSubmitted_;
}

bool XRRuntime::IsTrackingUnavailable() const
{
    return trackingUnavailable_;
}

bool XRRuntime::GetEyeResolution(uint32_t eye, uint32_t &width,
                                 uint32_t &height) const
{
    if (eye >= eyeSwapchains_.size() || !eyeSwapchains_[eye].width ||
        !eyeSwapchains_[eye].height)
        return false;
    width = eyeSwapchains_[eye].width;
    height = eyeSwapchains_[eye].height;
    return true;
}

void XRRuntime::DestroyColorSwapchains()
{
    for (auto &eye : eyeSwapchains_)
    {
        if (eye.handle != XR_NULL_HANDLE)
        {
            const XrResult result = xrDestroySwapchain(eye.handle);
            if (XR_FAILED(result))
            {
                std::cerr << "[XRRuntime] xrDestroySwapchain failed: "
                          << static_cast<int>(result) << std::endl;
            }
        }
    }
    eyeSwapchains_.clear();
    swapchainsReady_ = false;
}

void XRRuntime::DestroySession()
{
    DestroyColorSwapchains();
    dashboardLayer_.Destroy();

    input_.ResetSession();

    if (viewSpace_ != XR_NULL_HANDLE)
    {
        xrDestroySpace(viewSpace_);
        viewSpace_ = XR_NULL_HANDLE;
    }

    if (localSpace_ != XR_NULL_HANDLE)
    {
        xrDestroySpace(localSpace_);
        localSpace_ = XR_NULL_HANDLE;
    }

    if (session_ != XR_NULL_HANDLE)
    {
        xrDestroySession(session_);
        session_ = XR_NULL_HANDLE;
    }

    sessionRunning_ = false;
    sessionContext_ = nullptr;
    sessionState_ = XR_SESSION_STATE_UNKNOWN;
    exitRequested_ = false;
    framePreparationFailed_ = false;
    stereoFrameCopied_ = false;
    projectionLayerSubmitted_ = false;
    trackingUnavailable_ = false;
    waitingForCameraReported_ = false;
    frameBegun_ = false;
    frameShouldRender_ = false;
    frameHasViews_ = false;
    frameSucceeded_ = true;
    frameCount_ = 0;
    frameWindowStart_ = {};
    lastBeginCpuMs_ = 0.0;
    lastCameraRenderCpuMs_ = 0.0;
    viewConfigurationInspected_ = false;
}

void XRRuntime::Shutdown()
{
    DestroySession();

    input_.Destroy();

    if (instance_ != XR_NULL_HANDLE)
    {
        xrDestroyInstance(instance_);
        instance_ = XR_NULL_HANDLE;
    }

    systemId_ = XR_NULL_SYSTEM_ID;
    initialized_ = false;
}

bool XRRuntime::Fail(
    const std::string &message,
    XrResult result)
{
    status_ = message + " failed: " +
        std::to_string(static_cast<int>(result));
    Shutdown();
    return false;
}

bool XRRuntime::IsInitialized() const
{
    return initialized_;
}

bool XRRuntime::IsSessionRunning() const
{
    return sessionRunning_;
}

XrInstance XRRuntime::GetInstance() const
{
    return instance_;
}

XrSystemId XRRuntime::GetSystemId() const
{
    return systemId_;
}

XrSession XRRuntime::GetSession() const
{
    return session_;
}

XrSpace XRRuntime::GetLocalSpace() const
{
    return localSpace_;
}

std::string XRRuntime::GetStatus() const
{
    return status_;
}
