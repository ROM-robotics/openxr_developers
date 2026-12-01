#pragma once

#include <chrono>
#include <cstdint>
#include <vector>

#include <mujoco/mujoco.h>
#include <openxr/openxr.h>

#include "XRMath.hh"

// XRCamera သည် gz-harmonic series ၏ XRCamera class ကို MuJoCo အတွက်
// ပြန်ရေးထားသည်။ models/*.xml ထဲက named <camera> element ("xr_left_eye",
// "xr_right_eye") ကို mj_name2id ဖြင့်ရှာပြီး mjCAMERA_FIXED ဖြင့် render
// သည် — manual view-matrix တွက်ချက်မှု မလိုဘဲ MuJoCo ၏ public camera path
// ကိုသာ အားကိုးသည်။ [step05] မှစ၍ eye တစ်ခုစီအတွက် offscreen FBO render
// လုပ်ပြီး mjr_readPixels ကတစ်ဆင့် app ပိုင် GL_TEXTURE_2D သို့ ကူးထည့်သည်။
class XRCamera
{
public:
    static constexpr std::uint32_t kWidth = 1024;
    static constexpr std::uint32_t kHeight = 1024;

    ~XRCamera();

    bool FindScene(const mjModel *model);
    bool CreateStereoCameras();
    void Reset();

    bool HasCameras() const;
    int LeftCameraId() const;
    int RightCameraId() const;

    bool RenderStereo(
        const mjModel *model, mjData *data, const mjvOption *option,
        mjvScene *scene, mjrContext *context);
    bool RenderStereoDiagnostic(
        const mjModel *model, mjData *data, const mjvOption *option,
        mjvScene *scene, mjrContext *context);
    bool StereoRenderAttempted() const;
    bool ValidateStereoTextures();
    bool TestFramebufferBlit();

    // [step11] ထပ်တိုး — rate-limited continuous update (>=100 ms)၊
    // ယခင် GL texture object များကိုပင် ပြန်သုံးပြီး mjr_render ကို
    // ထပ်ခေါ်သည်။
    bool UpdateStereoFrame(
        const mjModel *model, mjData *data, const mjvOption *option,
        mjvScene *scene, mjrContext *context);
    std::uint64_t StereoFrameCount() const;
    std::int64_t MillisecondsSinceLastStereoRender() const;

    // Head-tracking ထပ်တိုး — models/*.xml ထဲက mocap body ("xr_tracked_left_anchor",
    // "xr_tracked_right_anchor") ၏ child camera ("xr_tracked_left_eye",
    // "xr_tracked_right_eye") ကို xrLocateViews ရဲ့ eye pose အစစ်ဖြင့်
    // frame တိုင်း drive လုပ်သည်။ mocap_pos/mocap_quat ကို set ပြီး
    // mj_kinematics ဖြင့် cam_xpos/cam_xmat ကို ချက်ချင်း refresh လုပ်ကာ
    // mjCAMERA_FIXED ဖြင့်ပင် render သည် — manual GL camera override
    // မလိုအပ်ပါ။ Model တွင် tracked camera မသတ်မှတ်ထားလျှင် false ပြန်ပေးသည်။
    bool UpdateTrackedViews(
        const mjModel *model, mjData *data, const mjvOption *option,
        mjvScene *scene, mjrContext *context, const XrView &leftView,
        const XrView &rightView);
    void RequestRecenter();

    unsigned int LeftTexture() const;
    unsigned int RightTexture() const;
    uint32_t GetLeftTextureId() const;
    uint32_t GetRightTextureId() const;
    const std::vector<unsigned char> &LeftPixels() const;
    const std::vector<unsigned char> &RightPixels() const;

private:
    const mjModel *model_ = nullptr;
    int leftCamId_ = -1;
    int rightCamId_ = -1;
    bool sceneWaitReported_ = false;
    bool camerasCreated_ = false;

    bool texturesCreated_ = false;
    unsigned int leftTexture_ = 0;
    unsigned int rightTexture_ = 0;
    std::vector<unsigned char> leftPixels_;
    std::vector<unsigned char> rightPixels_;
    bool stereoRenderAttempted_ = false;
    bool stereoRenderReady_ = false;
    bool textureValidationAttempted_ = false;
    bool textureValidationReady_ = false;
    bool blitTestAttempted_ = false;
    bool blitTestReady_ = false;
    std::chrono::steady_clock::time_point lastStereoRender_{};
    std::uint64_t stereoFrameCount_ = 0;

    // Head-tracking state ([step11] ထပ်တိုး)။
    bool trackedCamerasSearched_ = false;
    bool trackedCamerasFound_ = false;
    int trackedLeftCamId_ = -1;
    int trackedRightCamId_ = -1;
    int leftAnchorMocapId_ = -1;
    int rightAnchorMocapId_ = -1;
    bool neutralCaptured_ = false;
    bool recenterRequested_ = false;
    XRPose3 neutralLeftPose_{};
    XRPose3 neutralRightPose_{};
    // Tracked anchor ၏ ပုံသေ world pose — xr_tracked_*_anchor body သည်
    // calibration-free neutral orientation တွင် ဒီနေရာမှ +Y ဖက်ကို
    // ကြည့်မည်ဟု သတ်မှတ်ထားသည် (shapes.xml ၏ xr_left_eye/xr_right_eye
    // layout နှင့် ကိုက်ညီစေရန်)။
    XRPose3 worldAnchor_{
        {0.0, -3.0, 1.6},
        {0.70710678118654757, 0.0, 0.0, 0.70710678118654757}};

    bool EnsureTextures();
    bool RenderEye(
        const mjModel *model, int camId, mjData *data,
        const mjvOption *option, mjvScene *scene, mjrContext *context,
        unsigned int texture, std::vector<unsigned char> &pixels);
    bool FindTrackedCameras(const mjModel *model);
    void WriteMocapPose(
        const mjModel *model, mjData *data, int mocapId,
        const XRPose3 &pose) const;
};
