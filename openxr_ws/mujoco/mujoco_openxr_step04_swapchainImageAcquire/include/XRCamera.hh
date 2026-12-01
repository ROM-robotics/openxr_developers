#pragma once

#include <cstdint>

#include <mujoco/mujoco.h>

// XRCamera သည် gz-harmonic series ၏ XRCamera class ကို MuJoCo အတွက်
// ပြန်ရေးထားသည်။ Ogre2 runtime camera creation အစား models/*.xml ထဲက
// named <camera> element ("xr_left_eye", "xr_right_eye") ကို mj_name2id
// ဖြင့်ရှာထားသည် — manual view-matrix တွက်ချက်မှု လိုအပ်မှု မရှိစေရန်
// MuJoCo ၏ public mjCAMERA_FIXED path ကိုသာ အားကိုးသည်။ GL offscreen
// rendering သည် [step05 texture rendering] မှ စတင်ထည့်မည်ဖြစ်သည်။
class XRCamera
{
public:
    static constexpr std::uint32_t kWidth = 1024;
    static constexpr std::uint32_t kHeight = 1024;

    bool FindScene(const mjModel *model);
    bool CreateStereoCameras();
    void Reset();

    bool HasCameras() const;
    int LeftCameraId() const;
    int RightCameraId() const;

private:
    const mjModel *model_ = nullptr;
    int leftCamId_ = -1;
    int rightCamId_ = -1;
    bool sceneWaitReported_ = false;
    bool camerasCreated_ = false;
};
