#include "XRCamera.hh"

#include <GL/gl.h>

#include <iostream>
#include <limits>

#include "TextureBlit.hh"
#include "TextureValidation.hh"
#include "XRPoseConverter.hh"

XRCamera::~XRCamera()
{
    Reset();
}

bool XRCamera::FindScene(
    const mjModel *model)
{
    if (model_ == model && leftCamId_ >= 0 && rightCamId_ >= 0)
    {
        return true;
    }

    if (!model || model->nbody <= 0)
    {
        if (!sceneWaitReported_)
        {
            std::cerr << "[XRCamera] Waiting for a loaded MuJoCo model"
                      << std::endl;
            sceneWaitReported_ = true;
        }
        return false;
    }

    const int left = mj_name2id(model, mjOBJ_CAMERA, "xr_left_eye");
    const int right = mj_name2id(model, mjOBJ_CAMERA, "xr_right_eye");
    if (left < 0 || right < 0)
    {
        if (!sceneWaitReported_)
        {
            std::cerr << "[XRCamera] Waiting for xr_left_eye/xr_right_eye "
                         "camera definitions in the model" << std::endl;
            sceneWaitReported_ = true;
        }
        return false;
    }

    model_ = model;
    leftCamId_ = left;
    rightCamId_ = right;
    sceneWaitReported_ = false;

    std::cout << "[XRCamera] MuJoCo Scene Ready\n"
              << "Bodies: " << model_->nbody
              << "\nGeoms: " << model_->ngeom << std::endl;
    return true;
}

bool XRCamera::CreateStereoCameras()
{
    if (!model_ || leftCamId_ < 0 || rightCamId_ < 0)
    {
        std::cerr << "[XRCamera] Scene is not ready" << std::endl;
        return false;
    }

    if (camerasCreated_)
    {
        return true;
    }

    camerasCreated_ = true;

    std::cout << "[XRCamera] Stereo Cameras Created\n"
              << "Left camera id: " << leftCamId_
              << "\nRight camera id: " << rightCamId_
              << "\nResolution: " << kWidth << " x " << kHeight
              << " per eye" << std::endl;
    return true;
}

void XRCamera::Reset()
{
    if (texturesCreated_)
    {
        const unsigned int textures[2] = {leftTexture_, rightTexture_};
        glDeleteTextures(2, textures);
    }

    model_ = nullptr;
    leftCamId_ = -1;
    rightCamId_ = -1;
    sceneWaitReported_ = false;
    camerasCreated_ = false;
    texturesCreated_ = false;
    leftTexture_ = 0;
    rightTexture_ = 0;
    leftPixels_.clear();
    rightPixels_.clear();
    stereoRenderAttempted_ = false;
    stereoRenderReady_ = false;
    textureValidationAttempted_ = false;
    textureValidationReady_ = false;
    blitTestAttempted_ = false;
    blitTestReady_ = false;
    lastStereoRender_ = {};
    stereoFrameCount_ = 0;
    trackedCamerasSearched_ = false;
    trackedCamerasFound_ = false;
    trackedLeftCamId_ = -1;
    trackedRightCamId_ = -1;
    leftAnchorMocapId_ = -1;
    rightAnchorMocapId_ = -1;
    neutralCaptured_ = false;
    recenterRequested_ = false;
}

bool XRCamera::HasCameras() const
{
    return camerasCreated_;
}

int XRCamera::LeftCameraId() const
{
    return leftCamId_;
}

int XRCamera::RightCameraId() const
{
    return rightCamId_;
}

bool XRCamera::EnsureTextures()
{
    if (texturesCreated_)
    {
        return true;
    }

    unsigned int textures[2] = {0, 0};
    glGenTextures(2, textures);
    leftTexture_ = textures[0];
    rightTexture_ = textures[1];

    if (!leftTexture_ || !rightTexture_)
    {
        std::cerr << "[XRCamera] glGenTextures failed" << std::endl;
        return false;
    }

    for (const unsigned int texture : textures)
    {
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexImage2D(
            GL_TEXTURE_2D, 0, GL_RGB8, kWidth, kHeight, 0, GL_RGB,
            GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }
    glBindTexture(GL_TEXTURE_2D, 0);

    leftPixels_.assign(
        static_cast<std::size_t>(kWidth) * kHeight * 3, 0);
    rightPixels_.assign(
        static_cast<std::size_t>(kWidth) * kHeight * 3, 0);

    texturesCreated_ = true;
    return true;
}

bool XRCamera::RenderEye(
    const mjModel *model,
    int camId,
    mjData *data,
    const mjvOption *option,
    mjvScene *scene,
    mjrContext *context,
    unsigned int texture,
    std::vector<unsigned char> &pixels)
{
    // mjCAMERA_FIXED + fixedcamid သည် MuJoCo ၏ public/documented camera
    // path ဖြစ်ပြီး model ထဲက <camera> pose ကို scene->camera[0] သို့
    // မှန်ကန်စွာ ပြောင်းပေးသည် — manual mjvGLCamera basis တွက်ချက်မှုထက်
    // ယုံကြည်ရသည်။
    mjvCamera camera;
    mjv_defaultCamera(&camera);
    camera.type = mjCAMERA_FIXED;
    camera.fixedcamid = camId;
    mjv_updateScene(model, data, option, nullptr, &camera, mjCAT_ALL, scene);
    scene->stereo = mjSTEREO_NONE;

    mjr_setBuffer(mjFB_OFFSCREEN, context);
    mjr_resizeOffscreen(kWidth, kHeight, context);

    const mjrRect viewport{0, 0, static_cast<int>(kWidth),
        static_cast<int>(kHeight)};
    mjr_render(viewport, scene, context);
    mjr_readPixels(pixels.data(), nullptr, viewport, context);

    const int glError = mjr_getError();
    if (glError != GL_NO_ERROR)
    {
        std::cerr << "[XRCamera] OpenGL error during eye render: 0x"
                  << std::hex << glError << std::dec << std::endl;
        return false;
    }

    glBindTexture(GL_TEXTURE_2D, texture);
    glTexSubImage2D(
        GL_TEXTURE_2D, 0, 0, 0, kWidth, kHeight, GL_RGB, GL_UNSIGNED_BYTE,
        pixels.data());
    glBindTexture(GL_TEXTURE_2D, 0);

    return true;
}

bool XRCamera::RenderStereo(
    const mjModel *model,
    mjData *data,
    const mjvOption *option,
    mjvScene *scene,
    mjrContext *context)
{
    if (!camerasCreated_)
    {
        std::cerr << "[XRCamera] Stereo cameras are not ready" << std::endl;
        return false;
    }

    if (!EnsureTextures())
    {
        return false;
    }

    if (!RenderEye(model, leftCamId_, data, option, scene, context,
            leftTexture_, leftPixels_))
    {
        return false;
    }
    if (!RenderEye(model, rightCamId_, data, option, scene, context,
            rightTexture_, rightPixels_))
    {
        return false;
    }

    return true;
}

bool XRCamera::RenderStereoDiagnostic(
    const mjModel *model,
    mjData *data,
    const mjvOption *option,
    mjvScene *scene,
    mjrContext *context)
{
    if (stereoRenderReady_)
    {
        return true;
    }
    if (stereoRenderAttempted_)
    {
        return false;
    }
    if (!camerasCreated_)
    {
        std::cerr << "[XRCamera] Scene or stereo cameras are not ready"
                  << std::endl;
        return false;
    }

    stereoRenderAttempted_ = true;
    std::cout << "[XRCamera] Starting coordinated stereo render"
              << std::endl;

    if (!RenderStereo(model, data, option, scene, context))
    {
        std::cerr << "[XRCamera] Coordinated stereo render failed"
                  << std::endl;
        return false;
    }

    std::cout << "[XRCamera] Left texture ID: " << leftTexture_
              << "\n[XRCamera] Right texture ID: " << rightTexture_
              << std::endl;
    if (!leftTexture_ || !rightTexture_ || leftTexture_ == rightTexture_)
    {
        std::cerr << "[XRCamera] Invalid stereo render textures"
                  << std::endl;
        return false;
    }

    stereoRenderReady_ = true;
    lastStereoRender_ = std::chrono::steady_clock::now();
    std::cout << "[XRCamera] Coordinated Stereo Render SUCCESS"
              << std::endl;
    return true;
}

bool XRCamera::StereoRenderAttempted() const
{
    return stereoRenderAttempted_;
}

bool XRCamera::ValidateStereoTextures()
{
    if (!stereoRenderReady_ || !leftTexture_ || !rightTexture_)
    {
        std::cerr << "[XRCamera] Stereo textures are not ready" << std::endl;
        return false;
    }
    if (!textureValidationAttempted_)
    {
        textureValidationAttempted_ = true;
        textureValidationReady_ = texture_validation::ValidateStereoTextures(
            leftTexture_, rightTexture_);
    }
    return textureValidationReady_;
}

bool XRCamera::TestFramebufferBlit()
{
    if (!textureValidationReady_ || !leftTexture_)
    {
        std::cerr << "[XRCamera] Stereo texture validation is not ready"
                  << std::endl;
        return false;
    }
    if (!blitTestAttempted_)
    {
        blitTestAttempted_ = true;
        blitTestReady_ = texture_blit::TestFramebufferBlit(leftTexture_);
    }
    return blitTestReady_;
}

bool XRCamera::UpdateStereoFrame(
    const mjModel *model,
    mjData *data,
    const mjvOption *option,
    mjvScene *scene,
    mjrContext *context)
{
    if (!stereoRenderReady_)
    {
        std::cerr << "[XRCamera] Stereo frame update is not ready"
                  << std::endl;
        return false;
    }

    // Texture object (leftTexture_/rightTexture_) ကို EnsureTextures()
    // တစ်ကြိမ်သာ ဖန်တီးပြီး RenderEye() က glTexSubImage2D ဖြင့်သာ ပြန်ရေး
    // သောကြောင့် GL texture ID များ မပြောင်းပါ — frame တိုင်း ပြန်
    // validate လုပ်စရာ မလိုပါ။
    if (!RenderStereo(model, data, option, scene, context))
    {
        std::cerr << "[XRCamera] Continuous stereo render failed"
                  << std::endl;
        return false;
    }

    lastStereoRender_ = std::chrono::steady_clock::now();
    ++stereoFrameCount_;
    if (stereoFrameCount_ % 60 == 0)
    {
        std::cout << "[XRCamera] Continuous Stereo Frame: "
                  << stereoFrameCount_ << " | Left: " << leftTexture_
                  << " | Right: " << rightTexture_ << std::endl;
    }
    return true;
}

std::uint64_t XRCamera::StereoFrameCount() const
{
    return stereoFrameCount_;
}

std::int64_t XRCamera::MillisecondsSinceLastStereoRender() const
{
    if (lastStereoRender_ == std::chrono::steady_clock::time_point())
    {
        return std::numeric_limits<std::int64_t>::max();
    }
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - lastStereoRender_).count();
}

unsigned int XRCamera::LeftTexture() const
{
    return leftTexture_;
}

unsigned int XRCamera::RightTexture() const
{
    return rightTexture_;
}

uint32_t XRCamera::GetLeftTextureId() const
{
    return textureValidationReady_ ? leftTexture_ : 0;
}

uint32_t XRCamera::GetRightTextureId() const
{
    return textureValidationReady_ ? rightTexture_ : 0;
}

const std::vector<unsigned char> &XRCamera::LeftPixels() const
{
    return leftPixels_;
}

const std::vector<unsigned char> &XRCamera::RightPixels() const
{
    return rightPixels_;
}

bool XRCamera::FindTrackedCameras(
    const mjModel *model)
{
    if (trackedCamerasSearched_)
    {
        return trackedCamerasFound_;
    }
    trackedCamerasSearched_ = true;

    const int leftCam = mj_name2id(model, mjOBJ_CAMERA, "xr_tracked_left_eye");
    const int rightCam = mj_name2id(model, mjOBJ_CAMERA, "xr_tracked_right_eye");
    const int leftBody = mj_name2id(model, mjOBJ_BODY, "xr_tracked_left_anchor");
    const int rightBody = mj_name2id(model, mjOBJ_BODY, "xr_tracked_right_anchor");
    if (leftCam < 0 || rightCam < 0 || leftBody < 0 || rightBody < 0)
    {
        std::cerr << "[XRCamera] Model does not define xr_tracked_left_eye/"
                     "xr_tracked_right_eye mocap cameras; head tracking "
                     "disabled" << std::endl;
        return false;
    }

    const int leftMocap = model->body_mocapid[leftBody];
    const int rightMocap = model->body_mocapid[rightBody];
    if (leftMocap < 0 || rightMocap < 0)
    {
        std::cerr << "[XRCamera] xr_tracked_*_anchor bodies must be "
                     "mocap=\"true\"" << std::endl;
        return false;
    }

    trackedLeftCamId_ = leftCam;
    trackedRightCamId_ = rightCam;
    leftAnchorMocapId_ = leftMocap;
    rightAnchorMocapId_ = rightMocap;
    trackedCamerasFound_ = true;

    std::cout << "[XRCamera] Tracked stereo cameras found\n"
              << "Left tracked camera id: " << trackedLeftCamId_
              << "\nRight tracked camera id: " << trackedRightCamId_
              << std::endl;
    return true;
}

void XRCamera::WriteMocapPose(
    const mjModel * /*model*/,
    mjData *data,
    int mocapId,
    const XRPose3 &pose) const
{
    data->mocap_pos[3 * mocapId + 0] = pose.pos.x;
    data->mocap_pos[3 * mocapId + 1] = pose.pos.y;
    data->mocap_pos[3 * mocapId + 2] = pose.pos.z;
    data->mocap_quat[4 * mocapId + 0] = pose.rot.w;
    data->mocap_quat[4 * mocapId + 1] = pose.rot.x;
    data->mocap_quat[4 * mocapId + 2] = pose.rot.y;
    data->mocap_quat[4 * mocapId + 3] = pose.rot.z;
}

bool XRCamera::UpdateTrackedViews(
    const mjModel *model,
    mjData *data,
    const mjvOption *option,
    mjvScene *scene,
    mjrContext *context,
    const XrView &leftView,
    const XrView &rightView)
{
    if (!FindTrackedCameras(model))
    {
        return false;
    }
    if (!EnsureTextures())
    {
        return false;
    }

    const XRPose3 leftPose = XRPoseConverter::Convert(leftView.pose);
    const XRPose3 rightPose = XRPoseConverter::Convert(rightView.pose);

    if (!neutralCaptured_ || recenterRequested_)
    {
        neutralLeftPose_ = leftPose;
        neutralRightPose_ = rightPose;
        neutralCaptured_ = true;
        recenterRequested_ = false;
        std::cout << "[XRCamera] Tracking origin aligned to MuJoCo world "
                     "anchor" << std::endl;
    }

    // worldAnchor * neutral^-1 * current — Step11 doc ရှိ "ServiceStereo"
    // ဥပမာ အတိုင်း head motion ကို neutral pose မှ relative transform
    // အဖြစ် ယူပြီး ပုံသေ world anchor ပေါ်တွင် apply လုပ်သည်။
    const XRPose3 leftWorld = worldAnchor_ * neutralLeftPose_.Inverse() * leftPose;
    const XRPose3 rightWorld = worldAnchor_ * neutralRightPose_.Inverse() * rightPose;

    WriteMocapPose(model, data, leftAnchorMocapId_, leftWorld);
    WriteMocapPose(model, data, rightAnchorMocapId_, rightWorld);

    // mocap_pos/mocap_quat ပြောင်းပြီးချင်း cam_xpos/cam_xmat ကို frame
    // ချင်း delay မရှိ refresh လုပ်ရန် kinematics ကို ထပ်ခေါ်သည်
    // (mj_step ၏ dynamics integration ကို ထပ်မလုပ်ပါ)။
    mj_kinematics(model, data);

    if (!RenderEye(model, trackedLeftCamId_, data, option, scene, context,
            leftTexture_, leftPixels_))
    {
        return false;
    }
    if (!RenderEye(model, trackedRightCamId_, data, option, scene, context,
            rightTexture_, rightPixels_))
    {
        return false;
    }

    ++stereoFrameCount_;
    lastStereoRender_ = std::chrono::steady_clock::now();
    return true;
}

void XRCamera::RequestRecenter()
{
    recenterRequested_ = true;
}
