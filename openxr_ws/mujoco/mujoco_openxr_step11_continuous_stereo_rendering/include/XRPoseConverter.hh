#pragma once

#include <openxr/openxr.h>

#include "XRMath.hh"

// gz-harmonic ၏ XRPoseConverter ကို gz-math dependency မပါဘဲ ပြန်ရေးထားသည်။
// OpenXR pose (X right, Y up, -Z forward) ကို FLU (X forward, Y left, Z up)
// convention သို့ ပြောင်းသည် — QuestCalibration algorithm က FLU ကို
// အခြေခံထားသည်။ Position/Orientation formula များကို gz-harmonic reference
// မှ **မပြောင်းလဲဘဲ** တိုက်ရိုက် ကူးယူထားသည်။
namespace XRPoseConverter
{
inline XRVec3 Position(
    const XrVector3f &p)
{
    return {-p.z, -p.x, p.y};
}

inline XRQuat Orientation(
    const XrQuaternionf &q)
{
    // qC: OpenXR → FLU အတွက် ပုံသေ coordinate basis rotation။
    const XRQuat qC{0.5, 0.5, -0.5, -0.5};
    const XRQuat qXR{q.w, q.x, q.y, q.z};

    XRQuat result = qC * qXR * qC.Inverse();
    result.Normalize();
    return result;
}

inline XRPose3 Convert(
    const XrPosef &pose)
{
    return {Position(pose.position), Orientation(pose.orientation)};
}
}  // namespace XRPoseConverter
