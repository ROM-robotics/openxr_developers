#include "platform/linux/LinuxGraphicsContext.hh"
#include "xr/openxr/OpenXRDriver.hh"

#include <GL/gl.h>
#include <GL/glx.h>
#include <X11/Xlib.h>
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
#include <string>
#include <vector>

namespace
{
struct FakeRuntime
{
    uint32_t viewCount = 2;
    std::vector<int64_t> formats{0x8058};
    int failCreateAt = 0;
    int failImageAt = 0;
    int emptyImageAt = 0;
    int createCalls = 0;
    int destroyCalls = 0;
    bool invalidCreateInfo = false;
    bool oversizedView = false;
    std::vector<XrSwapchainCreateInfo> creates;
    std::vector<std::string> destructionOrder;
    std::vector<std::string> imageCalls;
    std::string failImageOperation;
    int failEye = 0;
    XrResult imageFailure = XR_ERROR_RUNTIME_FAILURE;
    bool invalidImageIndex = false;
    bool invalidImageInfo = false;
    bool shouldRender = true;
    bool readyEvent = false;
    bool failEndFrame = false;
    bool invalidEndInfo = false;
    int endFrameCalls = 0;
    int failCopyEye = 0;
    bool wrongContext = false;
    bool opaqueSupported = true;
    bool metaTouchPlusSupported = false;
    bool metaTouchPlusEnabled = false;
    XrPath metaTouchPlusPath = XR_NULL_PATH;
    std::vector<XrPath> suggestedProfiles;
    int blendCalls = 0;
    int failBlendCall = 0;
    uint32_t locatedViewCount = 2;
    XrViewStateFlags viewFlags = XR_VIEW_STATE_POSITION_VALID_BIT |
        XR_VIEW_STATE_ORIENTATION_VALID_BIT;
    XrResult locateResult = XR_SUCCESS;
    int locateCalls = 0;
    bool invalidLocateInfo = false;
    uint32_t submittedLayers = 0;
    XrView locatedViews[2]{};
} fake;

// XRRuntime widens each tangent by the default 15 % overscan before submitting.
bool SubmittedFovIsOverscanned(const XrFovf &submitted, const XrFovf &located)
{
    const auto widened = [](float angle) { return std::atan(std::tan(angle) * 1.15f); };
    return std::abs(submitted.angleLeft - widened(located.angleLeft)) < 1e-5f &&
           std::abs(submitted.angleRight - widened(located.angleRight)) < 1e-5f &&
           std::abs(submitted.angleUp - widened(located.angleUp)) < 1e-5f &&
           std::abs(submitted.angleDown - widened(located.angleDown)) < 1e-5f;
}
GLXFBConfig fakeConfig = reinterpret_cast<GLXFBConfig>(1);

XrResult XRAPI_CALL GraphicsRequirements(
    XrInstance, XrSystemId, XrGraphicsRequirementsOpenGLKHR *requirements)
{
    requirements->minApiVersionSupported = XR_MAKE_VERSION(3, 0, 0);
    requirements->maxApiVersionSupported = XR_MAKE_VERSION(4, 6, 0);
    return XR_SUCCESS;
}

void ResetCalls()
{
    fake.createCalls = 0;
    fake.destroyCalls = 0;
    fake.creates.clear();
    fake.destructionOrder.clear();
    fake.imageCalls.clear();
    fake.failImageOperation.clear();
    fake.failEye = 0;
    fake.imageFailure = XR_ERROR_RUNTIME_FAILURE;
    fake.invalidImageIndex = false;
    fake.invalidImageInfo = false;
    fake.shouldRender = true;
    fake.readyEvent = false;
    fake.failEndFrame = false;
    fake.invalidEndInfo = false;
    fake.endFrameCalls = 0;
    fake.failCopyEye = 0;
    fake.wrongContext = false;
    fake.blendCalls = 0;
    fake.failBlendCall = 0;
    fake.locatedViewCount = 2;
    fake.viewFlags = XR_VIEW_STATE_POSITION_VALID_BIT |
        XR_VIEW_STATE_ORIENTATION_VALID_BIT;
    fake.locateResult = XR_SUCCESS;
    fake.locateCalls = 0;
    fake.invalidLocateInfo = false;
    fake.submittedLayers = 0;
    fake.oversizedView = false;
    fake.metaTouchPlusSupported = false;
    fake.metaTouchPlusEnabled = false;
    fake.metaTouchPlusPath = XR_NULL_PATH;
    fake.suggestedProfiles.clear();
}
}

// Records the eye copies instead of touching OpenGL.
class FakeGraphics : public vr::IGraphicsBackend
{
public:
    const char *Name() const override { return "fake"; }
    bool BlitTexture(uint32_t source, uint32_t destination) override
    {
        fake.imageCalls.push_back("copy" + std::to_string(source) + ":" +
                                  std::to_string(destination));
        return source != static_cast<uint32_t>(100 + fake.failCopyEye);
    }
    bool ValidateStereoTextures(uint32_t, uint32_t) override { return true; }
    bool TestFramebufferBlit(uint32_t) override { return true; }
    bool UploadRGBA(uint32_t, uint32_t, uint32_t, const uint8_t *) override
    {
        return true;
    }
};

bool RenderFrame(vr::IXRDriver &driver, uint32_t left, uint32_t right)
{
    vr::XRFrame frame;
    return driver.BeginFrame(frame) && driver.EndFrame({left, right});
}

extern "C"
{
Display *glXGetCurrentDisplay() { return reinterpret_cast<Display *>(1); }
GLXContext glXGetCurrentContext()
{
    return reinterpret_cast<GLXContext>(fake.wrongContext ? 2 : 1);
}
GLXDrawable glXGetCurrentDrawable() { return 1; }
// The fake display must never reach the real GLX extension entry points.
__GLXextFuncPtr glXGetProcAddressARB(const GLubyte *) { return nullptr; }
const GLubyte *glGetString(GLenum)
{
    return reinterpret_cast<const GLubyte *>("mock");
}
int glXQueryContext(Display *, GLXContext, int, int *value)
{
    *value = 1;
    return 0;
}
GLXFBConfig *glXChooseFBConfig(Display *, int, const int *, int *count)
{
    *count = 1;
    return &fakeConfig;
}
int glXGetFBConfigAttrib(Display *, GLXFBConfig, int, int *value)
{
    *value = 1;
    return 0;
}
int XFree(void *) { return 0; }

XrResult xrEnumerateInstanceExtensionProperties(
    const char *, uint32_t capacity, uint32_t *count,
    XrExtensionProperties *properties)
{
    *count = fake.metaTouchPlusSupported ? 2 : 1;
    if (capacity)
    {
        std::strcpy(properties[0].extensionName,
                    XR_KHR_OPENGL_ENABLE_EXTENSION_NAME);
        if (capacity > 1 && fake.metaTouchPlusSupported)
            std::strcpy(properties[1].extensionName,
                        "XR_META_touch_controller_plus");
    }
    return XR_SUCCESS;
}
XrResult xrCreateInstance(const XrInstanceCreateInfo *info, XrInstance *instance)
{
    for (uint32_t i = 0; i < info->enabledExtensionCount; ++i)
        fake.metaTouchPlusEnabled |= std::strcmp(
            info->enabledExtensionNames[i],
            "XR_META_touch_controller_plus") == 0;
    *instance = reinterpret_cast<XrInstance>(1);
    return XR_SUCCESS;
}
XrResult xrStringToPath(XrInstance, const char *string, XrPath *path)
{
    static XrPath nextPath = 1;
    *path = nextPath++;
    if (std::strcmp(string,
                    "/interaction_profiles/meta/touch_controller_plus") == 0)
        fake.metaTouchPlusPath = *path;
    return XR_SUCCESS;
}
XrResult xrCreateActionSet(XrInstance, const XrActionSetCreateInfo *,
                           XrActionSet *actionSet)
{
    *actionSet = reinterpret_cast<XrActionSet>(2);
    return XR_SUCCESS;
}
XrResult xrDestroyActionSet(XrActionSet) { return XR_SUCCESS; }
XrResult xrCreateAction(XrActionSet, const XrActionCreateInfo *, XrAction *action)
{
    static uintptr_t nextAction = 10;
    *action = reinterpret_cast<XrAction>(nextAction++);
    return XR_SUCCESS;
}
XrResult xrDestroyAction(XrAction) { return XR_SUCCESS; }
XrResult xrSuggestInteractionProfileBindings(
    XrInstance, const XrInteractionProfileSuggestedBinding *suggestions)
{
    fake.suggestedProfiles.push_back(suggestions->interactionProfile);
    return XR_SUCCESS;
}
XrResult xrDestroyInstance(XrInstance)
{
    fake.destructionOrder.emplace_back("instance");
    return XR_SUCCESS;
}
XrResult xrGetInstanceProperties(XrInstance, XrInstanceProperties *properties)
{
    std::strcpy(properties->runtimeName, "mock runtime");
    return XR_SUCCESS;
}
XrResult xrGetSystem(XrInstance, const XrSystemGetInfo *, XrSystemId *id)
{
    *id = 1;
    return XR_SUCCESS;
}
XrResult xrGetSystemProperties(XrInstance, XrSystemId, XrSystemProperties *properties)
{
    std::strcpy(properties->systemName, "mock system");
    return XR_SUCCESS;
}
XrResult xrEnumerateEnvironmentBlendModes(
    XrInstance, XrSystemId, XrViewConfigurationType type,
    uint32_t capacity, uint32_t *count, XrEnvironmentBlendMode *modes)
{
    ++fake.blendCalls;
    if (fake.blendCalls == fake.failBlendCall)
        return XR_ERROR_RUNTIME_FAILURE;
    if (type != XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO)
        return XR_ERROR_VALIDATION_FAILURE;
    *count = 1;
    if (capacity)
        modes[0] = fake.opaqueSupported ? XR_ENVIRONMENT_BLEND_MODE_OPAQUE :
            XR_ENVIRONMENT_BLEND_MODE_ALPHA_BLEND;
    return XR_SUCCESS;
}
XrResult xrGetInstanceProcAddr(XrInstance, const char *, PFN_xrVoidFunction *function)
{
    *function = reinterpret_cast<PFN_xrVoidFunction>(GraphicsRequirements);
    return XR_SUCCESS;
}
XrResult xrCreateSession(XrInstance, const XrSessionCreateInfo *, XrSession *session)
{
    *session = reinterpret_cast<XrSession>(1);
    return XR_SUCCESS;
}
XrResult xrAttachSessionActionSets(
    XrSession, const XrSessionActionSetsAttachInfo *)
{
    return XR_SUCCESS;
}
XrResult xrCreateActionSpace(XrSession, const XrActionSpaceCreateInfo *, XrSpace *space)
{
    static uintptr_t nextSpace = 20;
    *space = reinterpret_cast<XrSpace>(nextSpace++);
    return XR_SUCCESS;
}
XrResult xrSyncActions(XrSession, const XrActionsSyncInfo *) { return XR_SUCCESS; }
XrResult xrGetCurrentInteractionProfile(
    XrSession, XrPath, XrInteractionProfileState *state)
{
    state->interactionProfile = XR_NULL_PATH;
    return XR_SUCCESS;
}
XrResult xrPathToString(XrInstance, XrPath, uint32_t, uint32_t *count, char *buffer)
{
    if (count) *count = 1;
    if (buffer) buffer[0] = '\0';
    return XR_SUCCESS;
}
XrResult xrGetActionStatePose(XrSession, const XrActionStateGetInfo *,
                              XrActionStatePose *state)
{
    state->isActive = XR_TRUE;
    return XR_SUCCESS;
}
XrResult xrGetActionStateFloat(XrSession, const XrActionStateGetInfo *,
                               XrActionStateFloat *state)
{
    state->isActive = XR_TRUE;
    state->currentState = 0.0f;
    return XR_SUCCESS;
}
XrResult xrGetActionStateVector2f(XrSession, const XrActionStateGetInfo *,
                                  XrActionStateVector2f *state)
{
    state->isActive = XR_TRUE;
    state->currentState = {0.0f, 0.0f};
    return XR_SUCCESS;
}
XrResult xrGetActionStateBoolean(XrSession, const XrActionStateGetInfo *,
                                 XrActionStateBoolean *state)
{
    state->isActive = XR_TRUE;
    state->currentState = XR_FALSE;
    return XR_SUCCESS;
}
XrResult xrApplyHapticFeedback(XrSession, const XrHapticActionInfo *,
                               const XrHapticBaseHeader *)
{
    return XR_SUCCESS;
}
XrResult xrLocateSpace(XrSpace, XrSpace, XrTime, XrSpaceLocation *location)
{
    location->locationFlags = XR_SPACE_LOCATION_POSITION_VALID_BIT |
        XR_SPACE_LOCATION_ORIENTATION_VALID_BIT;
    location->pose.orientation.w = 1.0f;
    return XR_SUCCESS;
}
XrResult xrDestroySession(XrSession)
{
    fake.destructionOrder.emplace_back("session");
    return XR_SUCCESS;
}
XrResult xrCreateReferenceSpace(
    XrSession, const XrReferenceSpaceCreateInfo *, XrSpace *space)
{
    *space = reinterpret_cast<XrSpace>(1);
    return XR_SUCCESS;
}
XrResult xrDestroySpace(XrSpace space)
{
    const auto value = reinterpret_cast<uintptr_t>(space);
    fake.destructionOrder.emplace_back(value >= 20 ? "controller_space" : "space");
    return XR_SUCCESS;
}
XrResult xrEnumerateViewConfigurationViews(
    XrInstance, XrSystemId, XrViewConfigurationType type,
    uint32_t capacity, uint32_t *count, XrViewConfigurationView *views)
{
    if (type != XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO)
    {
        return XR_ERROR_VALIDATION_FAILURE;
    }
    *count = fake.viewCount;
    if (capacity)
    {
        for (uint32_t i = 0; i < fake.viewCount; ++i)
        {
            if (views[i].type != XR_TYPE_VIEW_CONFIGURATION_VIEW)
            {
                return XR_ERROR_VALIDATION_FAILURE;
            }
            views[i].recommendedImageRectWidth = fake.oversizedView ?
                std::numeric_limits<uint32_t>::max() : 1000 + i;
            views[i].recommendedImageRectHeight = 1200 + i;
            views[i].recommendedSwapchainSampleCount = 1 + i;
        }
    }
    return XR_SUCCESS;
}
XrResult xrEnumerateSwapchainFormats(
    XrSession, uint32_t capacity, uint32_t *count, int64_t *formats)
{
    *count = fake.formats.size();
    if (capacity)
    {
        std::copy(fake.formats.begin(), fake.formats.end(), formats);
    }
    return XR_SUCCESS;
}
XrResult xrCreateSwapchain(
    XrSession, const XrSwapchainCreateInfo *info, XrSwapchain *swapchain)
{
    ++fake.createCalls;
    fake.creates.push_back(*info);
    if (fake.createCalls == fake.failCreateAt)
    {
        return XR_ERROR_RUNTIME_FAILURE;
    }
    if (info->type != XR_TYPE_SWAPCHAIN_CREATE_INFO ||
        info->usageFlags != XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT ||
        info->faceCount != 1 || info->arraySize != 1 || info->mipCount != 1)
    {
        fake.invalidCreateInfo = true;
    }
    *swapchain = reinterpret_cast<XrSwapchain>(
        static_cast<uintptr_t>(fake.createCalls));
    return XR_SUCCESS;
}
XrResult xrDestroySwapchain(XrSwapchain)
{
    ++fake.destroyCalls;
    fake.destructionOrder.emplace_back("swapchain");
    return XR_SUCCESS;
}
XrResult xrEnumerateSwapchainImages(
    XrSwapchain swapchain, uint32_t capacity, uint32_t *count,
    XrSwapchainImageBaseHeader *baseImages)
{
    const auto index = reinterpret_cast<uintptr_t>(swapchain);
    if (static_cast<int>(index) == fake.emptyImageAt)
    {
        *count = 0;
        return XR_SUCCESS;
    }
    if (static_cast<int>(index) == fake.failImageAt && capacity)
    {
        return XR_ERROR_RUNTIME_FAILURE;
    }
    *count = 2;
    if (capacity)
    {
        auto *images = reinterpret_cast<XrSwapchainImageOpenGLKHR *>(baseImages);
        for (uint32_t i = 0; i < *count; ++i)
        {
            if (images[i].type != XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_KHR)
            {
                return XR_ERROR_VALIDATION_FAILURE;
            }
            images[i].image = static_cast<uint32_t>(index * 10 + i);
        }
    }
    return XR_SUCCESS;
}
XrResult xrPollEvent(XrInstance, XrEventDataBuffer *event)
{
    if (!fake.readyEvent)
    {
        return XR_EVENT_UNAVAILABLE;
    }
    fake.readyEvent = false;
    auto *state = reinterpret_cast<XrEventDataSessionStateChanged *>(event);
    state->type = XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED;
    state->session = reinterpret_cast<XrSession>(1);
    state->state = XR_SESSION_STATE_READY;
    return XR_SUCCESS;
}
XrResult xrBeginSession(XrSession, const XrSessionBeginInfo *)
{
    return XR_SUCCESS;
}
XrResult xrWaitFrame(XrSession, const XrFrameWaitInfo *, XrFrameState *state)
{
    state->shouldRender = fake.shouldRender ? XR_TRUE : XR_FALSE;
    state->predictedDisplayTime = 123;
    return XR_SUCCESS;
}
XrResult xrBeginFrame(XrSession, const XrFrameBeginInfo *)
{
    return XR_SUCCESS;
}
XrResult xrLocateViews(
    XrSession, const XrViewLocateInfo *info, XrViewState *state,
    uint32_t capacity, uint32_t *count, XrView *views)
{
    ++fake.locateCalls;
    fake.invalidLocateInfo |= info->type != XR_TYPE_VIEW_LOCATE_INFO ||
        info->viewConfigurationType != XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO ||
        info->displayTime != 123 || info->space != reinterpret_cast<XrSpace>(1) ||
        state->type != XR_TYPE_VIEW_STATE || capacity != 2;
    for (uint32_t eye = 0; eye < capacity; ++eye)
    {
        fake.invalidLocateInfo |= views[eye].type != XR_TYPE_VIEW;
    }
    if (XR_FAILED(fake.locateResult))
        return fake.locateResult;
    *count = fake.locatedViewCount;
    state->viewStateFlags = fake.viewFlags;
    for (uint32_t eye = 0; eye < capacity; ++eye)
    {
        views[eye].pose.orientation = {0.0f, 0.0f, 0.0f, 1.0f};
        views[eye].pose.position = {static_cast<float>(eye), 2.0f, 3.0f};
        views[eye].fov = {-0.7f - 0.1f * eye, 0.8f, 0.9f, -0.6f};
        fake.locatedViews[eye] = views[eye];
    }
    return fake.locateResult;
}
XrResult xrEndFrame(XrSession, const XrFrameEndInfo *info)
{
    ++fake.endFrameCalls;
    fake.submittedLayers = info->layerCount;
    fake.invalidEndInfo |= info->type != XR_TYPE_FRAME_END_INFO ||
        info->displayTime != 123 ||
        info->environmentBlendMode != XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
    if (info->layerCount == 0)
    {
        fake.invalidEndInfo |= info->layers != nullptr;
    }
    else if (info->layerCount != 1 || !info->layers || !info->layers[0])
    {
        fake.invalidEndInfo = true;
    }
    else
    {
        const auto *layer = reinterpret_cast<const XrCompositionLayerProjection *>(
            info->layers[0]);
        fake.invalidEndInfo |= layer->type != XR_TYPE_COMPOSITION_LAYER_PROJECTION ||
            layer->next != nullptr || layer->layerFlags != 0 ||
            layer->space != reinterpret_cast<XrSpace>(1) || layer->viewCount != 2 ||
            !layer->views || fake.imageCalls.empty() ||
            fake.imageCalls.back() != "release2";
        if (layer->viewCount == 2 && layer->views)
        {
            for (uint32_t eye = 0; eye < 2; ++eye)
            {
                const auto &view = layer->views[eye];
                fake.invalidEndInfo |=
                    view.type != XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW ||
                    view.next != nullptr ||
                    std::memcmp(&view.pose, &fake.locatedViews[eye].pose,
                                sizeof(view.pose)) != 0 ||
                    !SubmittedFovIsOverscanned(view.fov,
                                               fake.locatedViews[eye].fov) ||
                    view.subImage.swapchain != reinterpret_cast<XrSwapchain>(
                        static_cast<uintptr_t>(eye + 1)) ||
                    view.subImage.imageRect.offset.x != 0 ||
                    view.subImage.imageRect.offset.y != 0 ||
                    view.subImage.imageRect.extent.width != static_cast<int32_t>(2 * (1000 + eye)) ||
                    view.subImage.imageRect.extent.height != static_cast<int32_t>(2 * (1200 + eye)) ||
                    view.subImage.imageArrayIndex != 0;
            }
        }
    }
    return fake.failEndFrame ? XR_ERROR_RUNTIME_FAILURE : XR_SUCCESS;
}
XrResult xrAcquireSwapchainImage(
    XrSwapchain swapchain, const XrSwapchainImageAcquireInfo *info, uint32_t *index)
{
    const int eye = static_cast<int>(reinterpret_cast<uintptr_t>(swapchain));
    fake.imageCalls.push_back("acquire" + std::to_string(eye));
    fake.invalidImageInfo |= info->type != XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO;
    if (fake.failImageOperation == "acquire" && fake.failEye == eye)
    {
        return fake.imageFailure;
    }
    *index = fake.invalidImageIndex ? 2 : 1;
    return XR_SUCCESS;
}
XrResult xrWaitSwapchainImage(
    XrSwapchain swapchain, const XrSwapchainImageWaitInfo *info)
{
    const int eye = static_cast<int>(reinterpret_cast<uintptr_t>(swapchain));
    fake.imageCalls.push_back("wait" + std::to_string(eye));
    fake.invalidImageInfo |= info->type != XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO ||
        info->timeout != XR_INFINITE_DURATION;
    if (fake.failImageOperation == "wait" && fake.failEye == eye)
    {
        return fake.imageFailure;
    }
    return XR_SUCCESS;
}
XrResult xrReleaseSwapchainImage(
    XrSwapchain swapchain, const XrSwapchainImageReleaseInfo *info)
{
    const int eye = static_cast<int>(reinterpret_cast<uintptr_t>(swapchain));
    fake.imageCalls.push_back("release" + std::to_string(eye));
    fake.invalidImageInfo |= info->type != XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO;
    if (fake.failImageOperation == "release" && fake.failEye == eye)
    {
        return fake.imageFailure;
    }
    return XR_SUCCESS;
}
}

#define REQUIRE(condition) \
    do { if (!(condition)) { \
        std::cerr << "Failed at line " << __LINE__ << ": " #condition << '\n'; \
        return 1; \
    } } while (false)

int main()
{
    // Doubling keeps the expected sizes exact: 2 x (1000 + eye) by 2 x (1200 + eye).
    vr::platform::LinuxGraphicsContext context;
    FakeGraphics graphics;
    vr::xr::OpenXRDriverOptions options;
    options.renderScale = 2.0f;
    options.disableWindowVsync = true;
    vr::xr::OpenXRDriver runtime(context, graphics, options);
    REQUIRE(!runtime.CreateSwapchains());
    REQUIRE(!runtime.SwapchainsReady());
    fake.opaqueSupported = false;
    REQUIRE(!runtime.Initialize());
    REQUIRE(runtime.StatusMessage().find("Opaque environment blend mode unavailable") !=
        std::string::npos);
    fake.opaqueSupported = true;
    ResetCalls();
    fake.failBlendCall = 2;
    REQUIRE(!runtime.Initialize());
    REQUIRE(runtime.StatusMessage().find("Environment blend mode enumeration") !=
        std::string::npos);
    ResetCalls();
    REQUIRE(runtime.Initialize());
    REQUIRE(runtime.CreateSession());

    fake.viewCount = 1;
    REQUIRE(!runtime.CreateSwapchains());
    REQUIRE(runtime.StatusMessage().find("Expected two stereo views") != std::string::npos);
    REQUIRE(fake.createCalls == 0);
    fake.viewCount = 2;

    fake.formats = {0x1234};
    REQUIRE(!runtime.CreateSwapchains());
    REQUIRE(runtime.StatusMessage().find("No compatible RGBA") != std::string::npos);
    REQUIRE(fake.createCalls == 0);
    fake.formats = {0x8058};

    fake.oversizedView = true;
    REQUIRE(!runtime.CreateSwapchains());
    REQUIRE(runtime.StatusMessage().find("Invalid recommended swapchain dimensions") !=
        std::string::npos);
    REQUIRE(fake.createCalls == 0);
    fake.oversizedView = false;

    fake.failCreateAt = 2;
    REQUIRE(!runtime.CreateSwapchains());
    REQUIRE(fake.destroyCalls == 1);
    REQUIRE(!runtime.SwapchainsReady());
    fake.failCreateAt = 0;
    ResetCalls();

    fake.failImageAt = 2;
    REQUIRE(!runtime.CreateSwapchains());
    REQUIRE(runtime.StatusMessage().find("Swapchain image enumeration failed") !=
        std::string::npos);
    REQUIRE(fake.destroyCalls == 2);
    REQUIRE(!runtime.SwapchainsReady());
    fake.failImageAt = 0;
    ResetCalls();

    fake.emptyImageAt = 2;
    REQUIRE(!runtime.CreateSwapchains());
    REQUIRE(runtime.StatusMessage() == "Swapchain has no images");
    REQUIRE(fake.destroyCalls == 2);
    fake.emptyImageAt = 0;
    ResetCalls();

    REQUIRE(runtime.CreateSwapchains());
    REQUIRE(runtime.SwapchainsReady());
    REQUIRE(!fake.invalidCreateInfo);
    REQUIRE(fake.creates.size() == 2);
    REQUIRE(fake.creates[0].format == 0x8058 && fake.creates[1].format == 0x8058);
    REQUIRE(fake.creates[0].width == 2000 && fake.creates[1].width == 2002);
    REQUIRE(fake.creates[0].height == 2400 && fake.creates[1].height == 2402);
    REQUIRE(fake.creates[0].sampleCount == 1 && fake.creates[1].sampleCount == 1);
    REQUIRE(runtime.CreateSwapchains());
    REQUIRE(fake.createCalls == 2);
    REQUIRE(runtime.RequestStop());
    REQUIRE(!runtime.SwapchainsReady());
    // The head-locked view space is destroyed before the local space.
    REQUIRE(fake.destructionOrder ==
        std::vector<std::string>({"swapchain", "swapchain",
            "controller_space", "controller_space", "controller_space",
            "controller_space", "space", "space", "session"}));

    ResetCalls();
    fake.formats = {0x8058, 0x8c43};
    REQUIRE(runtime.CreateSession());
    REQUIRE(runtime.CreateSwapchains());
    REQUIRE(fake.creates[0].format == 0x8c43 && fake.creates[1].format == 0x8c43);
    runtime.Shutdown();
    REQUIRE(fake.destructionOrder == std::vector<std::string>(
        {"swapchain", "swapchain", "controller_space", "controller_space",
         "controller_space", "controller_space", "space", "space", "session",
         "instance"}));

    for (const std::string &scenario :
         {"success", "no-render", "no-swapchain", "no-camera", "acquire",
          "wait", "timeout", "release", "invalid-index", "copy", "copy-release",
          "wrong-context", "cycle-and-end", "locate-error", "wrong-view-count",
          "invalid-position", "invalid-orientation", "end-error"})
    {
        ResetCalls();
        REQUIRE(runtime.Initialize());
        REQUIRE(runtime.CreateSession());
        fake.readyEvent = true;
        REQUIRE(runtime.PollEvents());
        REQUIRE(runtime.IsSessionRunning());
        if (scenario != "no-swapchain")
        {
            REQUIRE(runtime.CreateSwapchains());
        }

        fake.shouldRender = scenario != "no-render";
        fake.failEye = 2;
        if (scenario == "acquire" || scenario == "wait" || scenario == "release")
        {
            fake.failImageOperation = scenario;
        }
        else if (scenario == "timeout")
        {
            fake.failImageOperation = "wait";
            fake.imageFailure = XR_TIMEOUT_EXPIRED;
        }
        else if (scenario == "invalid-index")
        {
            fake.invalidImageIndex = true;
        }
        else if (scenario == "cycle-and-end")
        {
            fake.failImageOperation = "acquire";
            fake.failEndFrame = true;
        }
        else if (scenario == "copy" || scenario == "copy-release")
        {
            fake.failCopyEye = 2;
            if (scenario == "copy-release")
            {
                fake.failImageOperation = "release";
            }
        }
        else if (scenario == "wrong-context")
        {
            fake.wrongContext = true;
        }
        else if (scenario == "locate-error")
        {
            fake.locateResult = XR_ERROR_RUNTIME_FAILURE;
        }
        else if (scenario == "wrong-view-count")
        {
            fake.locatedViewCount = 1;
        }
        else if (scenario == "invalid-position")
        {
            fake.viewFlags = XR_VIEW_STATE_ORIENTATION_VALID_BIT;
        }
        else if (scenario == "invalid-orientation")
        {
            fake.viewFlags = XR_VIEW_STATE_POSITION_VALID_BIT;
        }
        else if (scenario == "end-error")
        {
            fake.failEndFrame = true;
        }

        bool succeeded = false;
        if (scenario == "success")
        {
            // The renderer runs between BeginFrame and EndFrame, before any
            // swapchain image is touched.
            vr::XRFrame frame;
            REQUIRE(runtime.BeginFrame(frame));
            REQUIRE(frame.shouldRender && frame.hasViews);
            REQUIRE(frame.predictedDisplayTime == 123);
            REQUIRE(fake.imageCalls.empty());
            // OpenXR (x, y, z) -> Gazebo FLU (-z, -x, y).
            REQUIRE((frame.views[1].pose.Pos() -
                     gz::math::Vector3d(-3.0, -1.0, 2.0)).Length() < 1e-6);
            REQUIRE(std::abs(frame.views[0].fov.angleRight -
                             std::atan(std::tan(0.8) * 1.15)) < 1e-5);
            succeeded = runtime.EndFrame({101, 102});
        }
        else
        {
            succeeded = RenderFrame(runtime, 
                scenario == "no-camera" ? 0 : 101, 102);
        }
        REQUIRE(succeeded == (scenario == "success" || scenario == "no-render" ||
            scenario == "no-swapchain" || scenario == "no-camera" ||
            scenario == "invalid-position" || scenario == "invalid-orientation"));
        REQUIRE(fake.endFrameCalls == 1);
        REQUIRE(!fake.invalidEndInfo);
        REQUIRE(!fake.invalidImageInfo);
        REQUIRE(!fake.invalidLocateInfo);
        REQUIRE(runtime.HasCopiedStereoFrame() ==
            (scenario == "success" || scenario == "end-error"));
        REQUIRE(runtime.HasSubmittedProjectionLayer() == (scenario == "success"));
        REQUIRE(fake.submittedLayers ==
            ((scenario == "success" || scenario == "end-error") ? 1u : 0u));
        if (scenario == "success" || scenario == "end-error")
        {
            REQUIRE(fake.imageCalls == std::vector<std::string>(
                {"acquire1", "wait1", "copy101:11", "release1",
                 "acquire2", "wait2", "copy102:21", "release2"}));
        }
        else if (scenario == "no-render" || scenario == "no-swapchain" ||
                 scenario == "no-camera" || scenario == "invalid-position" ||
                 scenario == "invalid-orientation")
        {
            REQUIRE(fake.imageCalls.empty());
            REQUIRE(fake.locateCalls ==
                ((scenario == "invalid-position" || scenario == "invalid-orientation" ||
                  scenario == "no-camera") ? 1 : 0));
            if (scenario == "invalid-position" || scenario == "invalid-orientation")
            {
                REQUIRE(runtime.IsTrackingUnavailable());
                fake.viewFlags = XR_VIEW_STATE_POSITION_VALID_BIT |
                    XR_VIEW_STATE_ORIENTATION_VALID_BIT;
                REQUIRE(RenderFrame(runtime, 101, 102));
                REQUIRE(!runtime.IsTrackingUnavailable());
                REQUIRE(runtime.HasSubmittedProjectionLayer());
                REQUIRE(fake.submittedLayers == 1 && !fake.invalidEndInfo);
            }
        }
        else
        {
            if (scenario == "invalid-index")
            {
                REQUIRE(fake.imageCalls == std::vector<std::string>(
                    {"acquire1", "wait1", "release1"}));
                REQUIRE(runtime.StatusMessage().find("Invalid acquired image index") !=
                    std::string::npos);
            }
            else if (scenario == "wrong-context")
            {
                REQUIRE(fake.imageCalls.empty());
                REQUIRE(runtime.StatusMessage().find("context") != std::string::npos);
            }
            else if (scenario == "locate-error" || scenario == "wrong-view-count")
            {
                REQUIRE(fake.imageCalls.empty());
                REQUIRE(runtime.StatusMessage().find(
                    scenario == "locate-error" ? "xrLocateViews failed" :
                    "Unexpected OpenXR view count") != std::string::npos);
            }
            else
            {
                const std::string operation =
                    scenario == "timeout" ? "wait" :
                    scenario == "cycle-and-end" ? "acquire" :
                    scenario == "copy-release" ? "copy" : scenario;
                std::vector<std::string> expected{
                    "acquire1", "wait1", "copy101:11", "release1", "acquire2"};
                if (operation != "acquire")
                    expected.push_back("wait2");
                if (operation == "release" || operation == "copy")
                {
                    expected.push_back("copy102:21");
                    expected.push_back("release2");
                }
                REQUIRE(fake.imageCalls == expected);
                REQUIRE(runtime.StatusMessage().find("eye 1") != std::string::npos);
                if (scenario == "copy-release")
                {
                    REQUIRE(runtime.StatusMessage().find("copy failed") != std::string::npos);
                    REQUIRE(runtime.StatusMessage().find("xrReleaseSwapchainImage failed") !=
                        std::string::npos);
                }
            }
            if (scenario == "cycle-and-end")
            {
                REQUIRE(runtime.StatusMessage().find("xrEndFrame failed") !=
                    std::string::npos);
            }
            const auto priorCalls = fake.imageCalls;
            const auto priorLocateCalls = fake.locateCalls;
            fake.failEndFrame = false;
            REQUIRE(RenderFrame(runtime, 101, 102));
            REQUIRE(fake.imageCalls == priorCalls);
            REQUIRE(fake.locateCalls == priorLocateCalls);
            REQUIRE(fake.endFrameCalls == 2);
            REQUIRE(fake.submittedLayers == 0);
        }
        if (scenario == "end-error")
            REQUIRE(runtime.StatusMessage().find("xrEndFrame failed") != std::string::npos);
        runtime.Shutdown();
    }

    ResetCalls();
    REQUIRE(runtime.Initialize());
    REQUIRE(runtime.CreateSession());
    fake.readyEvent = true;
    REQUIRE(runtime.PollEvents());
    REQUIRE(runtime.CreateSwapchains());
    REQUIRE(RenderFrame(runtime, 101, 102));
    REQUIRE(fake.submittedLayers == 1);
    const auto copiedCalls = fake.imageCalls;
    fake.viewFlags = 0;
    REQUIRE(RenderFrame(runtime, 101, 102));
    REQUIRE(runtime.IsTrackingUnavailable());
    REQUIRE(fake.submittedLayers == 0 && fake.imageCalls == copiedCalls);
    fake.viewFlags = XR_VIEW_STATE_POSITION_VALID_BIT |
        XR_VIEW_STATE_ORIENTATION_VALID_BIT;
    REQUIRE(RenderFrame(runtime, 101, 102));
    REQUIRE(!runtime.IsTrackingUnavailable());
    REQUIRE(fake.submittedLayers == 1 && !fake.invalidEndInfo);
    runtime.Shutdown();

    ResetCalls();
    REQUIRE(runtime.Initialize());
    REQUIRE(runtime.CreateSession());
    fake.readyEvent = true;
    REQUIRE(runtime.PollEvents());
    REQUIRE(runtime.CreateSwapchains());
    std::ostringstream logs;
    auto *oldBuffer = std::cout.rdbuf(logs.rdbuf());
    bool framesSucceeded = true;
    for (int i = 0; i < 119; ++i)
    {
        framesSucceeded = RenderFrame(runtime, 101, 102) && framesSucceeded;
    }
    const std::string before120 = logs.str();
    framesSucceeded = RenderFrame(runtime, 101, 102) && framesSucceeded;
    std::cout.rdbuf(oldBuffer);
    REQUIRE(framesSucceeded);
    REQUIRE(before120.find("| Copy SUCCESS") == std::string::npos);
    REQUIRE(logs.str().find("Eye 0 | Source texture: 101 | XR texture: 11") !=
        std::string::npos);
    REQUIRE(logs.str().find("Eye 1 | Source texture: 102 | XR texture: 21") !=
        std::string::npos);
    runtime.Shutdown();

    // A renderer failure stops projection until the session restarts.
    ResetCalls();
    REQUIRE(runtime.Initialize());
    REQUIRE(runtime.CreateSession());
    fake.readyEvent = true;
    REQUIRE(runtime.PollEvents());
    REQUIRE(runtime.CreateSwapchains());
    {
        vr::XRFrame frame;
        REQUIRE(runtime.BeginFrame(frame) && frame.hasViews);
        vr::FrameSubmission failed{101, 102, true, ""};
        REQUIRE(!runtime.EndFrame(failed));
        REQUIRE(fake.imageCalls.empty() && fake.submittedLayers == 0);
        REQUIRE(runtime.StatusMessage().find("camera update failed") != std::string::npos);
        const auto locates = fake.locateCalls;
        REQUIRE(RenderFrame(runtime, 101, 102));
        REQUIRE(fake.locateCalls == locates && fake.submittedLayers == 0);
    }
    runtime.Shutdown();

    ResetCalls();
    fake.metaTouchPlusSupported = true;
    REQUIRE(runtime.Initialize());
    REQUIRE(fake.metaTouchPlusEnabled);
    REQUIRE(fake.metaTouchPlusPath != XR_NULL_PATH);
    REQUIRE(fake.suggestedProfiles.size() == 2);
    REQUIRE(fake.suggestedProfiles.back() == fake.metaTouchPlusPath);
    runtime.Shutdown();

    std::cout << "Swapchain lifecycle tests passed\n";
    return 0;
}
