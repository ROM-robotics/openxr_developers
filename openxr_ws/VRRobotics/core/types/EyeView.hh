#pragma once

#include <gz/math/Pose3.hh>

namespace vr::core
{
// Field of view half-angles in radians (left/down are negative).
struct Fov
{
    double angleLeft = 0.0;
    double angleRight = 0.0;
    double angleUp = 0.0;
    double angleDown = 0.0;
};

// One eye as located by the XR runtime: pose in tracking space (Gazebo FLU
// axes) and the field of view the image must cover.
struct EyeView
{
    gz::math::Pose3d pose;
    Fov fov;
};
}
