#include "XRCamera.hh"

#include <GL/gl.h>

#include <iostream>

#include "TextureBlit.hh"
#include "TextureValidation.hh"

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
