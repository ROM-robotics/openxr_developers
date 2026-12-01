// QuestCalibration ၏ hold-accept/state-advance pipeline ကို synthetic
// (mock) OpenXR pose ဖြင့် real-time တိုင်တိုင် စစ်ဆေးသော test ဖြစ်သည်။
// gz-harmonic reference တွင် ဤ test မရှိသေးပါ — MuJoCo port အတွက်
// ထပ်ဆောင်းထားသည်။ CI runtime ကို တိုစေရန် state ၂ ခု (neutral + yaw -90)
// ကိုသာ full 10-second hold ဖြင့် စစ်ပြီး Cancel() ဖြင့် ရပ်သည်
// (12 state အပြည့် pass/fail ကို session အတွင်း manual calib_full
// standalone script ဖြင့် သီးခြား အတည်ပြုထားသည်)။
#include <chrono>
#include <cstdio>
#include <thread>

#include "QuestCalibration.hh"
#include "XRMath.hh"

namespace
{
XrQuaternionf ToOpenXR(
    const XRQuat &qTargetFlu)
{
    const XRQuat qC{0.5, 0.5, -0.5, -0.5};
    const XRQuat qOpenXr = qC.Inverse() * qTargetFlu * qC;
    return {static_cast<float>(qOpenXr.x), static_cast<float>(qOpenXr.y),
            static_cast<float>(qOpenXr.z), static_cast<float>(qOpenXr.w)};
}

void RunHold(
    QuestCalibration &cal,
    const XrPosef &pose,
    int holdSeconds)
{
    cal.ReadyForState();
    const auto start = std::chrono::steady_clock::now();
    while (std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now() - start)
               .count() < (holdSeconds * 1000 + 300))
    {
        cal.AddOpenXRPose(pose);
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        cal.Tick();
    }
}
}  // namespace

int main()
{
    QuestCalibration cal;
    cal.calibirateRollPitchYaw();

    const auto initial = cal.GetSnapshot();
    if (initial.status != "instruction" || initial.state != 1)
    {
        std::fprintf(stderr,
            "FAIL: expected initial state 1/instruction, got %d/%s\n",
            initial.state, initial.status.c_str());
        return 1;
    }

    // State 1: neutral (identity orientation).
    RunHold(cal, XrPosef{{0, 0, 0, 1}, {0, 0, 0}}, 10);
    const auto afterNeutral = cal.GetSnapshot();
    if (afterNeutral.state != 2)
    {
        std::fprintf(stderr,
            "FAIL: neutral hold did not advance to state 2 (state=%d)\n",
            afterNeutral.state);
        return 1;
    }

    // State 2: yaw -90 degrees (FLU), matching MakeSteps(Mode::Rotation).
    constexpr double kHalfYaw = -1.5707963267948966 / 2.0;
    const XRQuat qTarget(std::cos(kHalfYaw), 0, 0, std::sin(kHalfYaw));
    RunHold(cal, XrPosef{ToOpenXR(qTarget), {0, 0, 0}}, 10);
    const auto afterYaw = cal.GetSnapshot();
    if (afterYaw.state != 3)
    {
        std::fprintf(stderr,
            "FAIL: yaw hold did not advance to state 3 (state=%d)\n",
            afterYaw.state);
        return 1;
    }

    cal.Cancel();
    const auto afterCancel = cal.GetSnapshot();
    if (afterCancel.status != "cancelled")
    {
        std::fprintf(stderr, "FAIL: expected cancelled status, got %s\n",
            afterCancel.status.c_str());
        return 1;
    }

    std::printf("PASS: QuestCalibration advanced through 2 states and "
                "cancelled cleanly\n");
    return 0;
}
