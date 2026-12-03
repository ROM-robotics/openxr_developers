#include "xr/openxr/XRSession.hh"

#include <iostream>

#include "xr/openxr/XRInstance.hh"

namespace vr::xr
{
bool XRSession::Create(XrInstance instance, XrSystemId system,
                       const void *graphicsBinding, std::string &status)
{
    if (session_ != XR_NULL_HANDLE)
        return true;
    XrSessionCreateInfo info{XR_TYPE_SESSION_CREATE_INFO};
    info.next = graphicsBinding;
    info.systemId = system;
    const XrResult result = xrCreateSession(instance, &info, &session_);
    if (XR_FAILED(result))
    {
        session_ = XR_NULL_HANDLE;
        status = Failure("xrCreateSession", result);
        return false;
    }
    return true;
}

bool XRSession::CreateSpaces(std::string &status)
{
    XrReferenceSpaceCreateInfo info{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
    info.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_LOCAL;
    info.poseInReferenceSpace.orientation.w = 1.0f;
    XrResult result = xrCreateReferenceSpace(session_, &info, &localSpace_);
    if (XR_FAILED(result))
    {
        localSpace_ = XR_NULL_HANDLE;
        status = Failure("Reference space creation", result);
        return false;
    }
    info.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_VIEW;
    result = xrCreateReferenceSpace(session_, &info, &viewSpace_);
    if (XR_FAILED(result))
    {
        viewSpace_ = XR_NULL_HANDLE;
        status = Failure("View space creation", result);
        return false;
    }
    return true;
}

XRSession::StateResult XRSession::OnStateChanged(XrSessionState state,
                                                 std::string &status)
{
    state_ = state;
    std::cout << "[XRRuntime] Session state: " << static_cast<int>(state)
              << std::endl;
    switch (state)
    {
        case XR_SESSION_STATE_READY:
        {
            XrSessionBeginInfo info{XR_TYPE_SESSION_BEGIN_INFO};
            info.primaryViewConfigurationType =
                XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
            const XrResult result = xrBeginSession(session_, &info);
            if (XR_FAILED(result))
            {
                status = "xrBeginSession failed: " +
                    std::to_string(static_cast<int>(result));
                return StateResult::Error;
            }
            running_ = true;
            std::cout << "[XRRuntime] Session started" << std::endl;
            return StateResult::Began;
        }
        case XR_SESSION_STATE_STOPPING:
            if (running_)
            {
                const XrResult result = xrEndSession(session_);
                if (XR_FAILED(result))
                {
                    status = "xrEndSession failed: " +
                        std::to_string(static_cast<int>(result));
                    return StateResult::Error;
                }
            }
            running_ = false;
            std::cout << "[XRRuntime] Session ended" << std::endl;
            return StateResult::Ended;
        case XR_SESSION_STATE_EXITING:
        case XR_SESSION_STATE_LOSS_PENDING:
            return StateResult::Exit;
        default:
            return StateResult::None;
    }
}

bool XRSession::RequestExit(std::string &status)
{
    const XrResult result = xrRequestExitSession(session_);
    if (XR_FAILED(result))
    {
        status = "xrRequestExitSession failed: " +
            std::to_string(static_cast<int>(result));
        return false;
    }
    exitRequested_ = true;
    return true;
}

void XRSession::Destroy()
{
    // The head-locked view space goes before the local space.
    if (viewSpace_ != XR_NULL_HANDLE)
        xrDestroySpace(viewSpace_);
    if (localSpace_ != XR_NULL_HANDLE)
        xrDestroySpace(localSpace_);
    if (session_ != XR_NULL_HANDLE)
        xrDestroySession(session_);
    viewSpace_ = localSpace_ = XR_NULL_HANDLE;
    session_ = XR_NULL_HANDLE;
    state_ = XR_SESSION_STATE_UNKNOWN;
    running_ = false;
    exitRequested_ = false;
}
}
