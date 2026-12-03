#pragma once

#include <algorithm>
#include <cmath>

#include <gz/math/Pose3.hh>

// The controller-relative transform used while an object is held. The offset
// is taken once when the grab begins, so the object keeps its pose relative to
// the hand and does not jump; every frame the wanted pose is the hand pose
// times that offset (position and rotation together).
namespace vr::core::ObjectTransform
{
// Moving the hand less than this (metres / radians) is not yet a manipulation.
constexpr double kMovedDistance = 0.02;
constexpr double kMovedAngle = 0.05;

inline gz::math::Pose3d Offset(const gz::math::Pose3d &grip,
                               const gz::math::Pose3d &object)
{
    return grip.Inverse() * object;
}

inline gz::math::Pose3d Apply(const gz::math::Pose3d &grip,
                              const gz::math::Pose3d &offset)
{
    return grip * offset;
}

inline bool Moved(const gz::math::Pose3d &from, const gz::math::Pose3d &to)
{
    const auto delta = from.Inverse() * to;
    const auto axisAngle = delta.Rot();
    return delta.Pos().Length() > kMovedDistance ||
           2.0 * std::acos(std::min(1.0, std::abs(axisAngle.W()))) > kMovedAngle;
}
}
