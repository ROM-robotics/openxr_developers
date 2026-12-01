#include "MujocoOpenXR.hh"

#include <iostream>

MujocoOpenXR::MujocoOpenXR()
{
    // [step11 head-tracking ထပ်တိုး] — xrLocateViews အောင်မြင်တိုင်း
    // calibration သို့ pose sample ပို့ပြီး tracked eye render ကို
    // XRCamera::UpdateTrackedViews ဖြင့် လုပ်ပေးသည်။
    runtime_.SetCalibrationPoseObserver(
        [this](const XrPosef &headPose)
        {
            calibration_.AddOpenXRPose(headPose);
        });

    runtime_.SetTrackedViewsObserver(
        [this](const XrView &leftView, const XrView &rightView)
        {
            return xrCamera_.UpdateTrackedViews(
                model_, currentData_, currentOption_, currentScene_,
                currentContext_, leftView, rightView);
        });
}

void MujocoOpenXR::SetStatus(
    const std::string &status)
{
    status_ = status;
    std::cout << "[MujocoOpenXR] " << status_ << std::endl;
}

std::string MujocoOpenXR::Status() const
{
    const auto snapshot = calibration_.GetSnapshot();
    if (snapshot.status == "idle" || snapshot.status == "cancelled")
    {
        return status_;
    }
    return status_ + "\n[Calibration " + snapshot.phase + " " +
        std::to_string(snapshot.state) + "/" + std::to_string(snapshot.total) +
        "] " + snapshot.instruction + " (" + std::to_string(snapshot.seconds) +
        "/" + std::to_string(snapshot.duration) + "s)";
}

void MujocoOpenXR::CheckRuntime()
{
    checkRequested_.store(true);
}

void MujocoOpenXR::StartVR()
{
    SetStatus("Requesting OpenXR session...");
    startRequested_.store(true);
}

void MujocoOpenXR::StopVR()
{
    stopRequested_.store(true);
}

void MujocoOpenXR::RecenterVR()
{
    xrCamera_.RequestRecenter();
    SetStatus("Recenter requested; hold the desired neutral pose");
}

void MujocoOpenXR::TestStereoRendering()
{
    SetStatus("Requesting stereo render diagnostic...");
    stereoDiagnosticRequested_.store(true);
}

void MujocoOpenXR::StartContinuousTest()
{
    SetStatus("Requesting continuous stereo test...");
    continuousTestRequested_.store(true);
}

void MujocoOpenXR::StopContinuousTest()
{
    continuousTestStopRequested_.store(true);
}

void MujocoOpenXR::SetModel(
    const mjModel *model)
{
    model_ = model;
}

void MujocoOpenXR::CalibirateQuest()
{
    // VR session alive ပြီး tracking ရနေမှသာ calibration စလို့ရသည်။
    if (!runtime_.IsSessionRunning())
    {
        SetStatus("Please start VR Session before calibration");
        return;
    }
    calibration_.calibirateQuest();
    SetStatus(calibration_.GetSnapshot().instruction);
}

void MujocoOpenXR::CalibrationReady()
{
    calibration_.ReadyForState();
    SetStatus(calibration_.GetSnapshot().instruction);
}

void MujocoOpenXR::CalibrationCancel()
{
    calibration_.Cancel();
    SetStatus(calibration_.GetSnapshot().instruction);
}

void MujocoOpenXR::CalibrationTick()
{
    calibration_.Tick();
}

void MujocoOpenXR::RunStereoDiagnostic(
    bool requested,
    mjData *data,
    const mjvOption *option,
    mjvScene *scene,
    mjrContext *context)
{
    if (cameraCreationFailed_)
    {
        if (requested)
        {
            SetStatus("Stereo camera creation failed; see terminal");
        }
        return;
    }

    if (!xrCamera_.FindScene(model_))
    {
        if (requested)
        {
            stereoDiagnosticRequested_.store(true);
        }
        return;
    }

    if (!xrCamera_.CreateStereoCameras())
    {
        cameraCreationFailed_ = true;
        SetStatus("Stereo camera creation failed; see terminal");
        return;
    }

    const bool alreadyAttempted = xrCamera_.StereoRenderAttempted();
    const bool rendered = xrCamera_.RenderStereoDiagnostic(
        model_, data, option, scene, context);
    const bool validated = rendered && xrCamera_.ValidateStereoTextures();
    const bool blitted = validated && xrCamera_.TestFramebufferBlit();
    if (!alreadyAttempted || requested)
    {
        SetStatus(!rendered
            ? "Coordinated stereo render failed; see terminal"
            : !validated
                ? "Stereo texture validation failed; see terminal"
                : blitted
                    ? "Framebuffer blit succeeded (diagnostic)"
                    : "Framebuffer blit failed; see terminal");
    }
}

void MujocoOpenXR::ServiceStereo(
    bool requested,
    bool continuous,
    mjData *data,
    const mjvOption *option,
    mjvScene *scene,
    mjrContext *context)
{
    RunStereoDiagnostic(requested, data, option, scene, context);

    if (cameraCreationFailed_ || !continuous)
    {
        return;
    }

    const bool texturesReady =
        xrCamera_.GetLeftTextureId() && xrCamera_.GetRightTextureId();
    if (!texturesReady)
    {
        return;
    }

    // [step11] 100 ms interval ပြည့်မှသာ ထပ် render လုပ်သည် — 1000/100 = 10
    // FPS သည် diagnostic အများဆုံးနှုန်းသာဖြစ်ပြီး GUI event rate/rendering
    // load ကြောင့် လက်တွေ့တွင် ပိုနည်းနိုင်သည်။
    if (xrCamera_.MillisecondsSinceLastStereoRender() >= 100)
    {
        if (!xrCamera_.UpdateStereoFrame(model_, data, option, scene, context))
        {
            cameraUpdateFailed_ = true;
            continuousTestActive_ = false;
            continuousTestAnnounced_ = false;
            SetStatus("Stereo frame update failed; Stop VR Session to reset");
            return;
        }
    }

    if (!continuousTestAnnounced_)
    {
        continuousTestAnnounced_ = true;
        SetStatus("Continuous stereo test running");
    }
}

void MujocoOpenXR::OnRender(
    mjData *data,
    const mjvOption *option,
    mjvScene *scene,
    mjrContext *context)
{
    currentData_ = data;
    currentOption_ = option;
    currentScene_ = scene;
    currentContext_ = context;
    calibration_.Tick();

    if (stopRequested_.exchange(false))
    {
        startRequested_.store(false);
        stereoDiagnosticRequested_.store(false);
        continuousTestRequested_.store(false);
        continuousTestStopRequested_.store(false);
        continuousTestActive_ = false;
        continuousTestAnnounced_ = false;

        if (runtime_.RequestStop())
        {
            if (runtime_.GetSession() == XR_NULL_HANDLE)
            {
                xrCamera_.Reset();
                cameraCreationFailed_ = false;
                cameraUpdateFailed_ = false;
                SetStatus("OpenXR Session Stopped");
            }
            else
            {
                SetStatus("Stopping OpenXR Session...");
            }
        }
        else
        {
            SetStatus(runtime_.GetStatus());
        }
    }

    if (checkRequested_.exchange(false))
    {
        runtime_.Initialize();
        SetStatus(runtime_.GetStatus());
    }

    if (startRequested_.exchange(false) &&
        !sessionCreated_.load())
    {
        if (!runtime_.Initialize())
        {
            SetStatus(runtime_.GetStatus());
            return;
        }

        if (!runtime_.CreateSessionFromCurrentContext())
        {
            SetStatus(runtime_.GetStatus());
            return;
        }

        sessionCreated_.store(true);
        SetStatus("OpenXR Session Created");
    }

    if (continuousTestStopRequested_.exchange(false))
    {
        continuousTestActive_ = false;
        continuousTestAnnounced_ = false;
        SetStatus(runtime_.IsSessionRunning()
            ? "Continuous test stopped; VR rendering continues"
            : "Continuous stereo test stopped");
    }

    if (continuousTestRequested_.exchange(false))
    {
        if (cameraUpdateFailed_)
        {
            SetStatus("Stereo update failed; Stop VR Session to reset");
        }
        else
        {
            continuousTestActive_ = true;
            continuousTestAnnounced_ = false;
        }
    }

    const bool diagnosticRequested = stereoDiagnosticRequested_.exchange(
        false);
    if ((!sessionCreated_.load() || !runtime_.IsSessionRunning()) &&
        (diagnosticRequested || continuousTestActive_) &&
        !cameraUpdateFailed_)
    {
        ServiceStereo(diagnosticRequested, continuousTestActive_, data,
            option, scene, context);
    }

    if (!sessionCreated_.load())
    {
        return;
    }

    if (runtime_.GetSession() == XR_NULL_HANDLE)
    {
        sessionCreated_.store(false);
        xrCamera_.Reset();
        viewInspectionAttempted_ = false;
        cameraCreationFailed_ = false;
        cameraUpdateFailed_ = false;
        swapchainCreationFailed_ = false;
        SetStatus("OpenXR Session Stopped");
        return;
    }

    const bool wasRunning = runtime_.IsSessionRunning();

    if (!runtime_.PollEvents())
    {
        SetStatus(runtime_.GetStatus());
        sessionCreated_.store(runtime_.GetSession() != XR_NULL_HANDLE);
        if (runtime_.GetSession() == XR_NULL_HANDLE)
        {
            xrCamera_.Reset();
            viewInspectionAttempted_ = false;
            cameraCreationFailed_ = false;
            cameraUpdateFailed_ = false;
            swapchainCreationFailed_ = false;
        }
        return;
    }

    if (runtime_.GetSession() == XR_NULL_HANDLE)
    {
        sessionCreated_.store(false);
        xrCamera_.Reset();
        viewInspectionAttempted_ = false;
        cameraCreationFailed_ = false;
        cameraUpdateFailed_ = false;
        swapchainCreationFailed_ = false;
        SetStatus("OpenXR Session Stopped");
        return;
    }

    if (runtime_.IsSessionRunning())
    {
        if (!wasRunning)
        {
            SetStatus("VR Frame Loop Running");
        }

        if (!viewInspectionAttempted_)
        {
            viewInspectionAttempted_ = true;
            if (!runtime_.InspectViewConfiguration())
            {
                SetStatus(runtime_.GetStatus());
            }
        }

        if (!cameraUpdateFailed_)
        {
            ServiceStereo(false, continuousTestActive_, data, option, scene,
                context);
        }

        if (!swapchainCreationFailed_ && !runtime_.AreColorSwapchainsReady())
        {
            if (!runtime_.CreateColorSwapchains())
            {
                swapchainCreationFailed_ = true;
                const std::string error = runtime_.GetStatus();
                if (!runtime_.RequestStop())
                {
                    SetStatus(error + "\n" + runtime_.GetStatus());
                }
                else
                {
                    SetStatus(error);
                }
            }
            else
            {
                SetStatus("Stereo swapchains ready (diagnostic)");
            }
        }

        const bool previouslySubmitted =
            runtime_.HasSubmittedProjectionLayer();
        const bool trackingWasUnavailable = runtime_.IsTrackingUnavailable();
        if (!runtime_.RenderFrame(
                xrCamera_.GetLeftTextureId(), xrCamera_.GetRightTextureId()))
        {
            const std::string error = runtime_.GetStatus();
            if (!runtime_.RequestStop())
            {
                SetStatus(error + "\n" + runtime_.GetStatus());
            }
            else
            {
                SetStatus(error);
            }
        }
        else if (!trackingWasUnavailable && runtime_.IsTrackingUnavailable())
        {
            SetStatus("Tracking unavailable; projection skipped");
        }
        else if (runtime_.HasSubmittedProjectionLayer() &&
                 (!previouslySubmitted ||
                  (trackingWasUnavailable &&
                   !runtime_.IsTrackingUnavailable())))
        {
            SetStatus("Stereo projection layer submitted (diagnostic)");
        }
    }
}
