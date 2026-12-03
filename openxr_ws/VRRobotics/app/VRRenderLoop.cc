#include "app/VRRenderLoop.hh"

#include <iostream>

#include <QImage>

#include "core/timing/SimulationClock.hh"

namespace vr::app
{
namespace
{
double Now()
{
    return core::SimulationClock::Now();
}
}

VRRenderLoop::VRRenderLoop(Parts parts, CommandQueue &commands, Sink status,
                           Sink mode)
    : parts_(parts), commands_(commands), status_(std::move(status)),
      mode_(std::move(mode))
{
}

void VRRenderLoop::Transition(PluginStateMachine::Event event)
{
    const auto before = state_.Get();
    if (state_.Handle(event) && before != state_.Get())
        std::cout << "[XRPlugin] " << PluginStateMachine::Name(before) << " -> "
                  << PluginStateMachine::Name(state_.Get()) << std::endl;
}

void VRRenderLoop::Apply(const Command &command)
{
    switch (command.type)
    {
        case Command::Type::CheckRuntime:
            checkRequested_ = true;
            break;
        case Command::Type::StartVR:
            startRequested_ = true;
            break;
        case Command::Type::StopVR:
            stopRequested_ = true;
            break;
        case Command::Type::Recenter:
            parts_.core.RequestRecenter();
            break;
        case Command::Type::TestStereo:
            diagnosticRequested_ = true;
            break;
        case Command::Type::StartContinuousTest:
            continuousRequested_ = true;
            break;
        case Command::Type::StopContinuousTest:
            continuousStopRequested_ = true;
            break;
        case Command::Type::ReloadBindings:
            if (command.bindings)
            {
                parts_.core.Controller().SetBindings(*command.bindings);
                parts_.core.Controller().LogBindings();
                PublishMode(parts_.core.ModeName());
                status_("Bindings reloaded; mode " + parts_.core.ModeName());
            }
            break;
    }
}

void VRRenderLoop::ResetSimulatorSide()
{
    parts_.camera.Reset();
    parts_.simulator.Reset();
    parts_.core.Reset();
    parts_.scene.Reset();
}

void VRRenderLoop::SessionGone(bool announce)
{
    Transition(PluginStateMachine::Event::SessionDestroyed);
    sessionRunning_.store(false);
    ResetSimulatorSide();
    frames_.Reset();
    viewInspectionAttempted_ = false;
    cameraCreationFailed_ = false;
    cameraUpdateFailed_ = false;
    swapchainCreationFailed_ = false;
    if (announce)
        status_("OpenXR Session Stopped");
}

void VRRenderLoop::RequestStop(const std::string &error)
{
    if (!parts_.xr.RequestStop())
        status_(error + "\n" + parts_.xr.StatusMessage());
    else
        status_(error);
    Transition(PluginStateMachine::Event::StopRequested);
}

void VRRenderLoop::RunFrame()
{
    // 1. Commands from the UI thread.
    for (const auto &command : commands_.Drain())
        Apply(command);

    if (stopRequested_)
    {
        stopRequested_ = startRequested_ = diagnosticRequested_ = false;
        continuousRequested_ = continuousStopRequested_ = false;
        continuousTestActive_ = continuousTestAnnounced_ = false;
        if (parts_.xr.RequestStop())
        {
            Transition(PluginStateMachine::Event::StopRequested);
            if (!parts_.xr.HasSession())
                SessionGone(true);
            else
                status_("Stopping OpenXR Session...");
        }
        else
        {
            status_(parts_.xr.StatusMessage());
        }
    }

    if (continuousStopRequested_)
    {
        continuousStopRequested_ = false;
        continuousTestActive_ = continuousTestAnnounced_ = false;
        status_(parts_.xr.IsSessionRunning()
                    ? "Continuous test stopped; VR rendering continues"
                    : "Continuous stereo test stopped");
    }
    if (continuousRequested_)
    {
        continuousRequested_ = false;
        if (cameraUpdateFailed_)
            status_("Stereo update failed; Stop VR Session to reset");
        else
        {
            continuousTestActive_ = true;
            continuousTestAnnounced_ = false;
        }
    }

    if (checkRequested_)
    {
        checkRequested_ = false;
        if (parts_.xr.Initialize())
            Transition(PluginStateMachine::Event::RuntimeChecked);
        status_(parts_.xr.StatusMessage());
    }

    if (startRequested_ && !state_.HasSession())
    {
        startRequested_ = false;
        if (!startBlocked_.empty())
        {
            status_(startBlocked_);
            return;
        }
        Transition(PluginStateMachine::Event::StartRequested);
        if (!parts_.xr.Initialize() || !parts_.xr.CreateSession())
        {
            Transition(PluginStateMachine::Event::InitFailed);
            status_(parts_.xr.StatusMessage());
            return;
        }
        status_("OpenXR Session Created");
    }
    startRequested_ = false;

    // 2. Stereo diagnostics while no VR session renders.
    const bool diagnostic = diagnosticRequested_;
    diagnosticRequested_ = false;
    if ((!state_.HasSession() || !parts_.xr.IsSessionRunning()) &&
        (diagnostic || continuousTestActive_) && !cameraUpdateFailed_)
    {
        if (!ServiceStereo(diagnostic, continuousTestActive_))
            status_("Stereo frame update failed; Stop VR Session to reset");
    }

    if (!state_.HasSession())
        return;
    if (!parts_.xr.HasSession())
    {
        SessionGone(true);
        return;
    }

    // 3. Session state events.
    const bool wasRunning = parts_.xr.IsSessionRunning();
    if (!parts_.xr.PollEvents())
    {
        status_(parts_.xr.StatusMessage());
        if (!parts_.xr.HasSession())
            SessionGone(false);
        return;
    }
    if (!parts_.xr.HasSession())
    {
        SessionGone(true);
        return;
    }
    const bool running = parts_.xr.IsSessionRunning();
    sessionRunning_.store(running);
    if (running)
    {
        Transition(PluginStateMachine::Event::SessionReady);
        if (!wasRunning)
        {
            status_("VR Frame Loop Running");
            frames_.Reset();
        }
        RunSessionFrame(diagnostic);
    }
    else
    {
        Transition(PluginStateMachine::Event::SessionPaused);
    }
}

void VRRenderLoop::RunSessionFrame(bool diagnosticRequested)
{
    if (!viewInspectionAttempted_)
    {
        viewInspectionAttempted_ = true;
        if (!parts_.xr.InspectViewConfiguration())
            status_(parts_.xr.StatusMessage());
    }

    if (!cameraUpdateFailed_ && !ServiceStereo(diagnosticRequested, true, false))
        RequestStop("Stereo frame update failed; Stop VR Session to reset");

    if (!swapchainCreationFailed_ && !parts_.xr.SwapchainsReady())
    {
        if (!parts_.xr.CreateSwapchains())
        {
            swapchainCreationFailed_ = true;
            RequestStop(parts_.xr.StatusMessage());
        }
        else
            status_("Stereo swapchains ready (diagnostic)");
    }

    if (parts_.xr.SwapchainsReady())
    {
        uint32_t lw = 0, lh = 0, rw = 0, rh = 0;
        if (parts_.xr.EyeResolution(0, lw, lh) &&
            parts_.xr.EyeResolution(1, rw, rh) &&
            !parts_.camera.ConfigureEyeResolution(lw, lh, rw, rh))
        {
            cameraUpdateFailed_ = true;
            status_("Failed to configure Gazebo eye camera resolution");
        }
    }
    RunXRFrame();
}

void VRRenderLoop::RunXRFrame()
{
    auto &xr = parts_.xr;
    auto &sim = parts_.simulator;
    const bool previouslySubmitted = xr.HasSubmittedProjectionLayer();
    const bool trackingWasUnavailable = xr.IsTrackingUnavailable();

    frames_.BeginFrame(Now());
    XRFrame frame;
    bool ok = xr.BeginFrame(frame);
    FrameSubmission submission;
    if (ok && frame.hasViews)
    {
        sim.BeginFrame();
        const auto result =
            parts_.core.Update(sim, xr.Input(), frame.views, Now());
        SendHaptics(result.haptics);
        sim.UpdateVisuals(result.visuals);
        UpdateDashboard(result.visuals);
        if (!cameraUpdateFailed_)
        {
            frames_.RenderStarted(Now());
            if (!parts_.camera.RenderTrackedViews(
                    result.eyeWorld, {frame.views[0].fov, frame.views[1].fov}))
            {
                submission.failed = true;
                submission.error = "Gazebo tracked camera update failed";
            }
            frames_.RenderFinished(Now());
        }
    }
    submission.leftTexture =
        cameraUpdateFailed_ ? 0 : parts_.camera.GetLeftTextureId();
    submission.rightTexture =
        cameraUpdateFailed_ ? 0 : parts_.camera.GetRightTextureId();
    if (ok)
    {
        frames_.Submitting(Now());
        ok = xr.EndFrame(submission);
    }
    // Hold / release / pause / reset leave after xrEndFrame, asynchronously.
    sim.Flush();

    if (!ok)
    {
        RequestStop(xr.StatusMessage());
        return;
    }
    frames_.EndFrame(Now(), {frame.shouldRender, frame.predictedDisplayPeriodNs,
                             frame.predictedDisplayTime, xr.SubmittedLayers()});
    if (!trackingWasUnavailable && xr.IsTrackingUnavailable())
    {
        const auto hidden = parts_.core.HideControllers(sim, Now());
        SendHaptics(hidden.haptics);
        sim.UpdateVisuals(hidden.visuals);
        sim.Flush();
        status_("Tracking unavailable; projection skipped");
    }
    else if (xr.HasSubmittedProjectionLayer() &&
             (!previouslySubmitted ||
              (trackingWasUnavailable && !xr.IsTrackingUnavailable())))
    {
        status_("Stereo projection layer submitted (diagnostic)");
    }
}

void VRRenderLoop::UpdateDashboard(const core::VisualizationState &visuals)
{
    const bool visible =
        parts_.settings.dashboard && visuals.dashboard != core::DashboardMode::Off;
    parts_.xr.SetOverlayMode(visible ? visuals.dashboard
                                     : core::DashboardMode::Off);
    PublishMode(visuals.mode);
    auto *dashboard = parts_.dashboard;
    if (!dashboard)
        return;
    dashboard->SetActive(visible);
    if (!visible)
        return;
    const auto stats = frames_.GetStats();
    dashboard->SetFrameStats(stats.fps, stats.frameTimeMs, stats.budgetMs);
    dashboard->SetMode(visuals.mode);
    // At most one upload per frame, and only when the worker has a new image.
    QImage image;
    if (dashboard->TakeImage(image) && !image.isNull())
        parts_.xr.UpdateOverlayImage(image.constBits(),
                                     static_cast<uint32_t>(image.width()),
                                     static_cast<uint32_t>(image.height()));
}

void VRRenderLoop::SendHaptics(const std::vector<core::HapticRequest> &haptics)
{
    for (const auto &h : haptics)
        parts_.xr.Vibrate(h.hand, h.amplitude, h.seconds);
}

void VRRenderLoop::PublishMode(const std::string &mode)
{
    if (mode == lastMode_)
        return;
    lastMode_ = mode;
    mode_(mode);
}

void VRRenderLoop::RunStereoDiagnostic(bool requested)
{
    auto &camera = parts_.camera;
    if (cameraCreationFailed_)
    {
        if (requested)
            status_("Stereo camera creation failed; see terminal");
        return;
    }
    if (!camera.FindScene())
    {
        if (requested)
            diagnosticRequested_ = true;  // try again next frame
        return;
    }
    if (!camera.CreateStereoCameras())
    {
        cameraCreationFailed_ = true;
        status_("Stereo camera creation failed; see terminal");
        return;
    }
    const bool alreadyAttempted = camera.StereoRenderAttempted();
    const bool rendered = camera.RenderStereoDiagnostic();
    const bool validated = rendered && camera.ValidateStereoTextures();
    const bool blitted = validated && camera.TestFramebufferBlit();
    if (!alreadyAttempted || requested)
    {
        status_(!rendered ? "Coordinated stereo render failed; see terminal"
                : !validated ? "Stereo texture validation failed; see terminal"
                : blitted ? "Framebuffer blit succeeded (diagnostic)"
                          : "Framebuffer blit failed; see terminal");
    }
}

bool VRRenderLoop::ServiceStereo(bool requested, bool continuous,
                                 bool renderUntrackedFrame)
{
    auto &camera = parts_.camera;
    const bool alreadyAttempted = camera.StereoRenderAttempted();
    RunStereoDiagnostic(requested);
    const bool texturesReady =
        camera.GetLeftTextureId() && camera.GetRightTextureId();
    if (continuous &&
        (cameraCreationFailed_ ||
         (camera.StereoRenderAttempted() && !texturesReady) ||
         (renderUntrackedFrame && alreadyAttempted && texturesReady &&
          !camera.UpdateStereoFrame())))
    {
        cameraUpdateFailed_ = true;
        continuousTestActive_ = false;
        continuousTestAnnounced_ = false;
        return false;
    }
    if (continuousTestActive_ && !continuousTestAnnounced_ && texturesReady)
    {
        continuousTestAnnounced_ = true;
        status_("Continuous stereo test running");
    }
    return true;
}
}
