#pragma once

#include <cstdint>
#include <vector>

#include <mujoco/mujoco.h>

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

    bool EnsureTextures();
    bool RenderEye(
        const mjModel *model, int camId, mjData *data,
        const mjvOption *option, mjvScene *scene, mjrContext *context,
        unsigned int texture, std::vector<unsigned char> &pixels);
};
