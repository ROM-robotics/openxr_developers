#include "XRCamera.hh"

#include <iostream>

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
    model_ = nullptr;
    leftCamId_ = -1;
    rightCamId_ = -1;
    sceneWaitReported_ = false;
    camerasCreated_ = false;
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
