#include "MujocoOpenXR.hh"

#include <iostream>

void MujocoOpenXR::SetStatus(
    const std::string &status)
{
    status_ = status;
    std::cout << "[MujocoOpenXR] " << status_ << std::endl;
}

std::string MujocoOpenXR::Status() const
{
    return status_;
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

void MujocoOpenXR::TestStereoRendering()
{
    SetStatus("Requesting stereo render diagnostic...");
    stereoDiagnosticRequested_.store(true);
}

void MujocoOpenXR::SetModel(
    const mjModel *model)
{
    model_ = model;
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

void MujocoOpenXR::OnRender(
    mjData *data,
    const mjvOption *option,
    mjvScene *scene,
    mjrContext *context)
{
    if (stopRequested_.exchange(false))
    {
        startRequested_.store(false);
        stereoDiagnosticRequested_.store(false);

        if (runtime_.RequestStop())
        {
            if (runtime_.GetSession() == XR_NULL_HANDLE)
            {
                xrCamera_.Reset();
                cameraCreationFailed_ = false;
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

    if (stereoDiagnosticRequested_.exchange(false))
    {
        RunStereoDiagnostic(true, data, option, scene, context);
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

        RunStereoDiagnostic(false, data, option, scene, context);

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
