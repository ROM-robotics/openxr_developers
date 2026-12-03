#include "xr/openxr/XRFrameLoop.hh"

#include <cmath>
#include <iostream>

#include "xr/openxr/XRPoseConversion.hh"

namespace vr::xr
{
bool XRFrameLoop::Begin(XrSession session, std::string &status)
{
    XrFrameWaitInfo waitInfo{XR_TYPE_FRAME_WAIT_INFO};
    state_ = {XR_TYPE_FRAME_STATE};
    XrResult result = xrWaitFrame(session, &waitInfo, &state_);
    if (XR_FAILED(result))
    {
        status = "xrWaitFrame failed: " + std::to_string(static_cast<int>(result));
        return false;
    }
    XrFrameBeginInfo beginInfo{XR_TYPE_FRAME_BEGIN_INFO};
    result = xrBeginFrame(session, &beginInfo);
    if (XR_FAILED(result))
    {
        status = "xrBeginFrame failed: " + std::to_string(static_cast<int>(result));
        return false;
    }
    begun_ = true;
    return true;
}

XRFrameLoop::Location XRFrameLoop::Locate(XrSession session, XrSpace space,
                                          XrView (&views)[2],
                                          std::string &status)
{
    if (session == XR_NULL_HANDLE || space == XR_NULL_HANDLE)
    {
        status = "Session or local reference space is not ready";
        return Location::Error;
    }
    XrViewLocateInfo info{XR_TYPE_VIEW_LOCATE_INFO};
    info.viewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
    info.displayTime = state_.predictedDisplayTime;
    info.space = space;
    XrViewState viewState{XR_TYPE_VIEW_STATE};
    uint32_t count = 0;
    const XrResult result =
        xrLocateViews(session, &info, &viewState, 2, &count, views);
    if (XR_FAILED(result))
    {
        status = "xrLocateViews failed: " + std::to_string(static_cast<int>(result));
        return Location::Error;
    }
    if (count != 2)
    {
        status = "Unexpected OpenXR view count: " + std::to_string(count);
        return Location::Error;
    }
    constexpr XrViewStateFlags required = XR_VIEW_STATE_POSITION_VALID_BIT |
        XR_VIEW_STATE_ORIENTATION_VALID_BIT;
    if ((viewState.viewStateFlags & required) != required)
        return Location::TrackingUnavailable;

    if (count_ % 120 == 0)
    {
        constexpr double kDeg = 180.0 / 3.14159265358979323846;
        for (int eye = 0; eye < 2; ++eye)
        {
            const auto pose = ToGazebo(views[eye].pose);
            const auto rpy = pose.Rot().Euler();
            std::cout << "[XRTracking] Eye " << eye << " | Gazebo Position: "
                      << pose.Pos().X() << ", " << pose.Pos().Y() << ", "
                      << pose.Pos().Z() << " | Roll: " << rpy.X() * kDeg
                      << "° | Pitch: " << rpy.Y() * kDeg
                      << "° | Yaw: " << rpy.Z() * kDeg << "°" << std::endl;
        }
    }
    return Location::Ready;
}

void XRFrameLoop::Overscan(XrView (&views)[2], float overscan)
{
    const float scale = 1.0f + overscan;
    for (auto &view : views)
    {
        view.fov.angleLeft = std::atan(std::tan(view.fov.angleLeft) * scale);
        view.fov.angleRight = std::atan(std::tan(view.fov.angleRight) * scale);
        view.fov.angleUp = std::atan(std::tan(view.fov.angleUp) * scale);
        view.fov.angleDown = std::atan(std::tan(view.fov.angleDown) * scale);
    }
}

bool XRFrameLoop::End(XrSession session,
                      const XrCompositionLayerBaseHeader *const *layers,
                      uint32_t layerCount, std::string &status)
{
    XrFrameEndInfo info{XR_TYPE_FRAME_END_INFO};
    info.displayTime = state_.predictedDisplayTime;
    info.environmentBlendMode = XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
    info.layerCount = layerCount;
    info.layers = layerCount ? layers : nullptr;
    const XrResult result = xrEndFrame(session, &info);
    begun_ = false;
    if (XR_FAILED(result))
    {
        status += "xrEndFrame failed: " + std::to_string(static_cast<int>(result));
        return false;
    }
    ++count_;
    return true;
}
}
