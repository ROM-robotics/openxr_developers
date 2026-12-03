#pragma once

#include <openxr/openxr.h>

#include "core/tracking/CoordinateTransformer.hh"
#include "core/types/EyeView.hh"

// OpenXR structs -> core types. The basis change itself lives in the core's
// CoordinateTransformer; this only unpacks the OpenXR structs.
namespace vr::xr
{
inline gz::math::Pose3d ToGazebo(const XrPosef &pose)
{
    return core::CoordinateTransformer::PoseFromOpenXR(
        pose.position.x, pose.position.y, pose.position.z,
        pose.orientation.w, pose.orientation.x, pose.orientation.y,
        pose.orientation.z);
}

inline core::Fov ToFov(const XrFovf &fov)
{
    return {fov.angleLeft, fov.angleRight, fov.angleUp, fov.angleDown};
}
}
