#pragma once

#include <atomic>
#include <string>

#include <mujoco/mujoco.h>

#include "XRCamera.hh"
#include "XRRuntime.hh"

// MujocoOpenXR သည် gz-harmonic series ရှိ GazeboOpenXR Qt plugin ကို
// Qt/QML မလိုအပ်သော MuJoCo viewer loop ပုံစံဖြင့် ပြန်ရေးထားသည်။
// GLFW key callback က CheckRuntime/StartVR/StopVR ကို request flag အဖြစ်
// set ပေးပြီး main render loop ၏ OnRender() ကို frame တိုင်း ခေါ်သည်။
class MujocoOpenXR
{
public:
    MujocoOpenXR() = default;
    ~MujocoOpenXR() = default;

    MujocoOpenXR(const MujocoOpenXR &) = delete;
    MujocoOpenXR &operator=(const MujocoOpenXR &) = delete;

    void CheckRuntime();
    void StartVR();
    void StopVR();
    void TestStereoRendering();

    // main.cc မှ model load ပြီးချိန် တစ်ကြိမ်သာ ခေါ်ရမည်။
    void SetModel(const mjModel *model);

    // Main loop မှ frame တိုင်း ခေါ်ရမည်။ gz-harmonic ၏
    // GazeboOpenXR::OnRender() နှင့် တူညီသော request handling order ဖြစ်သည်။
    // data/option/scene/context တို့ကို main.cc ကသာ ပိုင်ဆိုင်သဖြင့်
    // frame တိုင်း parameter အဖြစ် ပေးပို့ရသည်။
    void OnRender(
        mjData *data, const mjvOption *option, mjvScene *scene,
        mjrContext *context);

    std::string Status() const;

private:
    XRRuntime runtime_;
    XRCamera xrCamera_;
    const mjModel *model_ = nullptr;

    std::string status_ = "OpenXR not initialized";

    std::atomic<bool> checkRequested_{false};
    std::atomic<bool> startRequested_{false};
    std::atomic<bool> stopRequested_{false};
    std::atomic<bool> stereoDiagnosticRequested_{false};
    std::atomic<bool> sessionCreated_{false};
    bool viewInspectionAttempted_ = false;
    bool cameraCreationFailed_ = false;
    bool swapchainCreationFailed_ = false;

    void SetStatus(const std::string &status);
    void RunStereoDiagnostic(
        bool requested, mjData *data, const mjvOption *option,
        mjvScene *scene, mjrContext *context);
};
