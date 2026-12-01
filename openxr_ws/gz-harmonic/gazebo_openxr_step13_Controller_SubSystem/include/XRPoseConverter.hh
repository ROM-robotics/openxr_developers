#pragma once

#include <openxr/openxr.h>
#include <gz/math/Pose3.hh>

#include <gz/math/Quaternion.hh>
#include <gz/math/Vector3.hh>
namespace XRPoseConverter
{

inline gz::math::Vector3d 
Position(const XrVector3f &p)
{
    return {-p.z, -p.x, p.y};
}

inline gz::math::Quaterniond 
Orientation(const XrQuaternionf &q)
{
    // OpenXR coordinates -> Gazebo FLU coordinates.
    //
    // qC describes the constant coordinate
    // basis rotation.
    const gz::math::Quaterniond qC(
        0.5, 0.5, -0.5, -0.5);

    const gz::math::Quaterniond qXR(
        q.w, q.x, q.y, q.z);

    gz::math::Quaterniond result =
        qC * qXR * qC.Inverse();

    result.Normalize();
    return result;
}

inline gz::math::Pose3d 
Convert(const XrPosef &pose)
{
    return {
        Position(pose.position),
        Orientation(pose.orientation)
    };
}

}
