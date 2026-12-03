#pragma once

#include <gz/math/Pose3.hh>
#include <gz/math/Quaternion.hh>
#include <gz/math/Vector3.hh>

// The single place that converts between the OpenXR tracking convention
// (right-handed, +Y up, -Z forward) and Gazebo's FLU convention (+X forward,
// +Y left, +Z up), and that composes tracking space into the world.
// Takes plain numbers so the core never includes OpenXR headers.
namespace vr::core::CoordinateTransformer
{
inline gz::math::Vector3d PositionFromOpenXR(double x, double y, double z)
{
    return {-z, -x, y};
}

inline gz::math::Quaterniond OrientationFromOpenXR(double w, double x,
                                                   double y, double z)
{
    // qC is the constant change of basis from OpenXR to FLU.
    const gz::math::Quaterniond qC(0.5, 0.5, -0.5, -0.5);
    const gz::math::Quaterniond qXR(w, x, y, z);
    gz::math::Quaterniond result = qC * qXR * qC.Inverse();
    result.Normalize();
    return result;
}

inline gz::math::Pose3d PoseFromOpenXR(double px, double py, double pz,
                                       double qw, double qx, double qy,
                                       double qz)
{
    return {PositionFromOpenXR(px, py, pz),
            OrientationFromOpenXR(qw, qx, qy, qz)};
}

// Tracking space -> Gazebo world, shared by eyes and controllers so they stay
// aligned after a recenter: worldAnchor * neutralTracking^-1.
inline gz::math::Pose3d TrackingToWorld(const gz::math::Pose3d &worldAnchor,
                                        const gz::math::Pose3d &neutral)
{
    return worldAnchor * neutral.Inverse();
}
}
