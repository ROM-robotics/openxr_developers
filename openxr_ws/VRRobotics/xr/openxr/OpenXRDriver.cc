#include "xr/openxr/OpenXRDriver.hh"

#include <iostream>

#include "xr/devices/meta_quest/QuestCapabilities.hh"
#include "xr/devices/meta_quest/QuestExtensions.hh"
#include "xr/openxr/XRHaptic.hh"
#include "xr/openxr/XRPoseConversion.hh"

namespace vr::xr
{
OpenXRDriver::OpenXRDriver(IGraphicsContext &context,
                           IGraphicsBackend &graphics,
                           OpenXRDriverOptions options)
    : context_(context), graphics_(graphics), options_(std::move(options))
{
    if (options_.devices.empty())
        options_.devices.push_back(core::DeviceProfile::MetaQuestTouch());
}

OpenXRDriver::~OpenXRDriver()
{
    Shutdown();
}

bool OpenXRDriver::Fail(const std::string &status)
{
    status_ = status;
    Shutdown();
    return false;
}

const core::DeviceProfile &OpenXRDriver::SelectDevice()
{
    const auto &system = instance_.SystemName();
    const core::DeviceProfile *chosen = nullptr;
    if (options_.device == "auto")
    {
        for (const auto &device : options_.devices)
        {
            for (const auto &match : device.systemMatch)
            {
                if (!chosen && !match.empty() &&
                    system.find(match) != std::string::npos)
                    chosen = &device;
            }
        }
    }
    const std::string wanted =
        options_.device == "auto" ? options_.fallbackDevice : options_.device;
    for (const auto &device : options_.devices)
    {
        if (!chosen && device.name == wanted)
            chosen = &device;
    }
    if (!chosen)
        chosen = &options_.devices.front();

    device_.runtimeName = instance_.RuntimeName();
    device_.systemName = system;
    device_.deviceProfile = chosen->name;
    device_.detectedModel = quest::DetectModel(system);
    std::cout << "[XRDevice] system '" << system << "' -> device profile '"
              << chosen->name << "'"
              << (device_.detectedModel.empty()
                      ? std::string(" (model not reported by the runtime)")
                      : " (model " + device_.detectedModel + ")")
              << std::endl;
    if (!options_.expectedDevice.empty() && !device_.detectedModel.empty() &&
        device_.detectedModel != options_.expectedDevice)
        std::cerr << "[XRDevice] Expected " << options_.expectedDevice
                  << " but the runtime reports " << device_.detectedModel
                  << std::endl;
    return *chosen;
}

bool OpenXRDriver::Initialize()
{
    if (initialized_)
        return true;

    std::vector<std::string> optional{quest::kDisplayRefreshRate};
    for (const auto &device : options_.devices)
        for (const auto &extra : device.alsoSuggest)
            if (!extra.requiresExtension.empty())
                optional.push_back(extra.requiresExtension);
    if (!instance_.Create(optional, status_))
        return Fail(status_);
    if (!instance_.QuerySystem(status_))
        return Fail(status_);

    const auto &device = SelectDevice();
    if (!actions_.Initialize(instance_.Handle(), device,
                             instance_.EnabledExtensions()))
        return Fail(std::string("XRInput initialization failed: ") +
                    actions_.LastError());
    status_ += "\nDevice profile: " + device.name;
    initialized_ = true;
    return true;
}

bool OpenXRDriver::CreateSession()
{
    if (HasSession())
        return true;
    if (!initialized_)
    {
        status_ = "OpenXR runtime is not initialized";
        return false;
    }
    std::string error;
    if (!context_.CaptureCurrent(error))
    {
        status_ = error;
        return false;
    }
    if (!session_.Create(instance_.Handle(), instance_.System(),
                         context_.OpenXRGraphicsBinding(), status_))
        return Fail(status_);
    if (!actions_.AttachSession(session_.Handle()))
    {
        status_ = std::string("XRInput session attachment failed: ") +
            actions_.LastError();
        DestroySession();
        return false;
    }
    if (!session_.CreateSpaces(status_))
        return Fail(status_);
    status_ = "OpenXR Session Created Successfully";
    std::cout << "[XRRuntime] " << status_ << std::endl;
    return true;
}

bool OpenXRDriver::PollEvents()
{
    if (instance_.Handle() == XR_NULL_HANDLE)
        return false;
    const bool refreshRates = instance_.Enabled(quest::kDisplayRefreshRate);
    while (true)
    {
        XrEventDataBuffer event{XR_TYPE_EVENT_DATA_BUFFER};
        const XrResult result = xrPollEvent(instance_.Handle(), &event);
        if (result == XR_EVENT_UNAVAILABLE)
            break;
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
        if (refreshRates && quest::HandleRefreshRateEvent(event))
            continue;
        if (event.type == XR_TYPE_EVENT_DATA_INTERACTION_PROFILE_CHANGED)
        {
            const auto *changed =
                reinterpret_cast<const XrEventDataInteractionProfileChanged *>(
                    &event);
            if (changed->session == session_.Handle())
                actions_.LogCurrentInteractionProfiles();
            continue;
        }
        if (event.type != XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED)
            continue;
        const auto *changed =
            reinterpret_cast<const XrEventDataSessionStateChanged *>(&event);
        if (changed->session != session_.Handle())
            continue;

        switch (session_.OnStateChanged(changed->state, status_))
        {
            case XRSession::StateResult::Error:
                return false;
            case XRSession::StateResult::Began:
                frame_.Reset();
                if (refreshRates)
                    quest::RequestDisplayRefreshRate(
                        instance_.Handle(), session_.Handle(), options_.refreshHz);
                break;
            case XRSession::StateResult::Exit:
                DestroySession();
                status_ = "OpenXR session closed";
                return true;
            default:
                break;
        }
    }
    if (session_.ExitComplete())
    {
        DestroySession();
        status_ = "OpenXR Session Stopped";
    }
    return true;
}

bool OpenXRDriver::RequestStop()
{
    if (!HasSession() || session_.ExitRequested())
        return true;
    if (!session_.Running())
    {
        DestroySession();
        return true;
    }
    return session_.RequestExit(status_);
}

bool OpenXRDriver::InspectViewConfiguration()
{
    if (viewConfigurationInspected_)
        return true;
    if (!swapchain_.Inspect(instance_.Handle(), instance_.System(),
                            session_.Handle(), status_))
        return false;
    viewConfigurationInspected_ = true;
    return true;
}

bool OpenXRDriver::CreateSwapchains()
{
    return swapchain_.Create(instance_.Handle(), instance_.System(),
                             session_.Handle(), options_.renderScale, status_);
}

bool OpenXRDriver::EyeResolution(uint32_t eye, uint32_t &width,
                                 uint32_t &height) const
{
    if (eye >= swapchain_.Count() || !swapchain_.EyeAt(eye).width ||
        !swapchain_.EyeAt(eye).height)
        return false;
    width = swapchain_.EyeAt(eye).width;
    height = swapchain_.EyeAt(eye).height;
    return true;
}

bool OpenXRDriver::BeginFrame(XRFrame &frame)
{
    frame = {};
    if (!session_.Running() || !HasSession() || frame_.Begun())
    {
        status_ = frame_.Begun() ? "BeginXRFrame called before ending prior frame"
                                 : "OpenXR session is not running";
        return false;
    }
    if (!frame_.Begin(session_.Handle(), status_))
        return false;
    if (options_.disableWindowVsync)
        context_.DisableVsync();

    const auto &state = frame_.State();
    frameShouldRender_ = state.shouldRender;
    frameHasViews_ = false;
    frameSucceeded_ = true;
    activeViews_[0] = {XR_TYPE_VIEW};
    activeViews_[1] = {XR_TYPE_VIEW};

    if (frameShouldRender_ && session_.LocalSpace() != XR_NULL_HANDLE &&
        !actions_.Sync(session_.LocalSpace(), state.predictedDisplayTime, input_))
        std::cerr << "[XRRuntime] Controller diagnostic failed: "
                  << actions_.LastError() << std::endl;

    if (frameShouldRender_ && swapchain_.Ready() && !framePreparationFailed_)
    {
        waitingForCameraReported_ = false;
        const auto location = frame_.Locate(session_.Handle(),
                                            session_.LocalSpace(),
                                            activeViews_, status_);
        if (location == XRFrameLoop::Location::Error)
        {
            frameSucceeded_ = false;
            framePreparationFailed_ = true;
            std::cerr << "[XRRuntime] Frame preparation failed: " << status_
                      << std::endl;
        }
        else if (location == XRFrameLoop::Location::TrackingUnavailable)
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
            XRFrameLoop::Overscan(activeViews_, options_.fovOverscan);
            for (int eye = 0; eye < 2; ++eye)
            {
                frame.views[eye].pose = ToGazebo(activeViews_[eye].pose);
                frame.views[eye].fov = ToFov(activeViews_[eye].fov);
            }
        }
    }
    frame.shouldRender = frameShouldRender_;
    frame.hasViews = frameHasViews_;
    frame.trackingUnavailable = trackingUnavailable_;
    frame.predictedDisplayTime = state.predictedDisplayTime;
    frame.predictedDisplayPeriodNs = state.predictedDisplayPeriod;
    return true;
}

uint32_t OpenXRDriver::BuildLayers(
    const XrCompositionLayerBaseHeader *(&layers)[2],
    XrCompositionLayerProjectionView (&views)[2],
    XrCompositionLayerProjection &projection, XrCompositionLayerQuad &dashboard)
{
    for (std::size_t eye = 0; eye < 2; ++eye)
    {
        const auto &swapchain = swapchain_.EyeAt(eye);
        views[eye].pose = activeViews_[eye].pose;
        views[eye].fov = activeViews_[eye].fov;
        views[eye].subImage.swapchain = swapchain.handle;
        views[eye].subImage.imageRect.offset = {0, 0};
        views[eye].subImage.imageRect.extent = {
            static_cast<int32_t>(swapchain.width),
            static_cast<int32_t>(swapchain.height)};
        views[eye].subImage.imageArrayIndex = 0;
    }
    projection.space = session_.LocalSpace();
    projection.viewCount = 2;
    projection.views = views;
    layers[0] = reinterpret_cast<const XrCompositionLayerBaseHeader *>(&projection);
    uint32_t count = 1;

    // The dashboard goes on top of the world, in front of the eyes.
    if (overlay_ == core::DashboardMode::Off || !quad_.Ready())
        return count;
    bool placed = false;
    if (overlay_ == core::DashboardMode::Wrist)
    {
        // Above the left controller, tilted towards the face.
        const XrSpace grip = actions_.GripSpace(0);
        if (grip != XR_NULL_HANDLE && input_.hands[0].gripValid)
        {
            XrPosef pose{};
            pose.orientation = {-0.1736f, 0.0f, 0.0f, 0.9848f};
            pose.position = {0.0f, 0.14f, 0.0f};
            dashboard = quad_.Layer(grip, pose, {0.32f, 0.20f});
            placed = true;
        }
    }
    else if (session_.ViewSpace() != XR_NULL_HANDLE)
    {
        XrPosef pose{};
        pose.orientation.w = 1.0f;
        pose.position = {-0.05f, -0.22f, -0.8f};
        dashboard = quad_.Layer(session_.ViewSpace(), pose, {0.50f, 0.3125f});
        placed = true;
    }
    if (placed)
        layers[count++] =
            reinterpret_cast<const XrCompositionLayerBaseHeader *>(&dashboard);
    return count;
}

bool OpenXRDriver::EndFrame(const FrameSubmission &submission)
{
    if (!frame_.Begun() || !HasSession())
    {
        status_ = "EndXRFrame called without a begun frame";
        return false;
    }
    if (submission.failed && frameHasViews_ && !framePreparationFailed_)
    {
        status_ = submission.error.empty() ? "Gazebo tracked camera update failed"
                                           : submission.error;
        frameSucceeded_ = false;
        framePreparationFailed_ = true;
        std::cerr << "[XRRuntime] Frame preparation failed: " << status_
                  << std::endl;
    }

    XrCompositionLayerProjectionView views[2]{
        {XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW},
        {XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW}};
    XrCompositionLayerProjection projection{XR_TYPE_COMPOSITION_LAYER_PROJECTION};
    XrCompositionLayerQuad dashboard{XR_TYPE_COMPOSITION_LAYER_QUAD};
    const XrCompositionLayerBaseHeader *layers[2]{};
    uint32_t layerCount = 0;

    if (frameShouldRender_ && frameHasViews_ && !framePreparationFailed_ &&
        submission.leftTexture && submission.rightTexture)
    {
        if (!context_.IsCapturedContextCurrent())
        {
            status_ = "OpenXR session graphics context is not current";
            frameSucceeded_ = false;
        }
        else
        {
            const uint32_t sources[] = {submission.leftTexture,
                                        submission.rightTexture};
            frameSucceeded_ = swapchain_.Copy(&graphics_, sources,
                                              frame_.LogThisFrame(), status_);
        }
        if (frameSucceeded_)
        {
            if (!stereoFrameCopied_)
            {
                stereoFrameCopied_ = true;
                std::cout << "[XRRuntime] Stereo swapchain copy SUCCESS"
                          << std::endl;
            }
            layerCount = BuildLayers(layers, views, projection, dashboard);
        }
        else
        {
            framePreparationFailed_ = true;
            std::cerr << "[XRRuntime] Frame preparation failed: " << status_
                      << std::endl;
        }
    }
    else if (frameShouldRender_ && swapchain_.Ready() &&
             !framePreparationFailed_ && !waitingForCameraReported_)
    {
        std::cerr << "[XRRuntime] Waiting for validated stereo camera textures"
                  << std::endl;
        waitingForCameraReported_ = true;
    }

    std::string endStatus = frameSucceeded_ ? std::string() : status_ + "\n";
    if (!frame_.End(session_.Handle(), layers, layerCount, endStatus))
    {
        status_ = endStatus;
        submittedLayers_ = 0;
        return false;
    }
    submittedLayers_ = layerCount;
    if (layerCount && !projectionLayerSubmitted_)
    {
        projectionLayerSubmitted_ = true;
        std::cout << "[XRRuntime] Stereo projection layer submitted" << std::endl;
    }
    return frameSucceeded_;
}

bool OpenXRDriver::Vibrate(unsigned int hand, float amplitude, float seconds)
{
    if (!actions_.Attached() || hand > 1)
        return false;
    return XRHaptic::Vibrate(session_.Handle(), actions_.HapticAction(hand),
                             hand, amplitude, seconds);
}

bool OpenXRDriver::UpdateOverlayImage(const uint8_t *rgba, uint32_t width,
                                      uint32_t height)
{
    if (!HasSession() || !swapchain_.Format() || !rgba || !width || !height)
        return false;
    if (!quad_.Created() &&
        !quad_.Create(session_.Handle(), swapchain_.Format(), width, height))
        return false;
    if (quad_.Width() != width || quad_.Height() != height)
        return false;
    return quad_.Upload(graphics_, rgba);
}

void OpenXRDriver::DestroySession()
{
    swapchain_.Destroy();
    quad_.Destroy();
    actions_.ResetSession();
    session_.Destroy();
    context_.Release();
    frame_.Reset();
    input_ = {};
    submittedLayers_ = 0;
    viewConfigurationInspected_ = false;
    framePreparationFailed_ = false;
    stereoFrameCopied_ = false;
    projectionLayerSubmitted_ = false;
    trackingUnavailable_ = false;
    waitingForCameraReported_ = false;
    frameShouldRender_ = false;
    frameHasViews_ = false;
    frameSucceeded_ = true;
}

void OpenXRDriver::Shutdown()
{
    DestroySession();
    actions_.Destroy();
    instance_.Destroy();
    initialized_ = false;
}
}
