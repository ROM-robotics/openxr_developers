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

void MujocoOpenXR::SetModel(
    const mjModel *model)
{
    model_ = model;
}

void MujocoOpenXR::OnRender()
{
    if (stopRequested_.exchange(false))
    {
        startRequested_.store(false);

        if (runtime_.RequestStop())
        {
            SetStatus("Stopping OpenXR Session...");
        }
        else
        {
            SetStatus(runtime_.GetStatus());
        }

        xrCamera_.Reset();
        viewInspectionAttempted_ = false;
        cameraCreationFailed_ = false;
        swapchainCreationFailed_ = false;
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

    if (!sessionCreated_.load())
    {
        return;
    }

    if (runtime_.GetSession() == XR_NULL_HANDLE)
    {
        sessionCreated_.store(false);
        SetStatus("OpenXR Session Stopped");
        xrCamera_.Reset();
        viewInspectionAttempted_ = false;
        cameraCreationFailed_ = false;
        swapchainCreationFailed_ = false;
        return;
    }

    const bool wasRunning = runtime_.IsSessionRunning();

    if (!runtime_.PollEvents())
    {
        SetStatus(runtime_.GetStatus());
        sessionCreated_.store(runtime_.GetSession() != XR_NULL_HANDLE);
        return;
    }

    if (runtime_.GetSession() == XR_NULL_HANDLE)
    {
        sessionCreated_.store(false);
        SetStatus("OpenXR Session Stopped");
        xrCamera_.Reset();
        viewInspectionAttempted_ = false;
        cameraCreationFailed_ = false;
        swapchainCreationFailed_ = false;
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

        if (!cameraCreationFailed_ && xrCamera_.FindScene(model_) &&
            !xrCamera_.CreateStereoCameras())
        {
            cameraCreationFailed_ = true;
            SetStatus("Stereo camera creation failed; see terminal");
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

        if (!runtime_.RenderFrame())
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
    }
}
