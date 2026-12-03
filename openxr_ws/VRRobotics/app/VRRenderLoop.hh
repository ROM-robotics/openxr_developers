#pragma once

#include <atomic>
#include <functional>
#include <string>

#include "app/CommandQueue.hh"
#include "app/PluginStateMachine.hh"
#include "config/Settings.hh"
#include "core/CoreEngine.hh"
#include "core/timing/FrameCoordinator.hh"
#include "core/visualization/dashboard/Dashboard.hh"
#include "interfaces/IXRDriver.hh"
#include "simulators/gazebo_harmonic/gui/GazeboCamera.hh"
#include "simulators/gazebo_harmonic/gui/GazeboDriver.hh"
#include "simulators/gazebo_harmonic/gui/GazeboScene.hh"

namespace vr::app
{
// Everything that runs on the render thread, once per Gazebo render event:
//   drain commands / state machine -> xrPollEvent -> BeginFrame (input,
//   views) -> transport snapshot -> core update -> Ogre2 stereo render ->
//   swapchain copy + dashboard upload -> EndFrame -> publish hold/release.
// It owns no Qt objects; status goes back through `StatusSink`, which the
// plugin delivers with Qt::QueuedConnection (thread rule 3).
class VRRenderLoop
{
public:
    struct Parts
    {
        IXRDriver &xr;
        gazebo::GazeboScene &scene;
        gazebo::GazeboDriver &simulator;
        gazebo::GazeboCamera &camera;
        core::CoreEngine &core;
        core::Dashboard *dashboard;  // null when the feature is off
        const config::Settings &settings;
    };
    using Sink = std::function<void(const std::string &)>;

    VRRenderLoop(Parts parts, CommandQueue &commands, Sink status, Sink mode);

    void RunFrame();

    // Read from the UI thread (calibration start check).
    bool SessionRunning() const { return sessionRunning_.load(); }
    PluginStateMachine::State State() const { return state_.Get(); }
    // A failed profile/requirement check refuses StartVR with this reason.
    void BlockStart(const std::string &reason) { startBlocked_ = reason; }

private:
    void Apply(const Command &command);
    void Transition(PluginStateMachine::Event event);
    void ResetSimulatorSide();
    void SessionGone(bool announce);
    void RequestStop(const std::string &error);
    void RunStereoDiagnostic(bool requested);
    bool ServiceStereo(bool requested, bool continuous,
                       bool renderUntrackedFrame = true);
    void RunSessionFrame(bool diagnosticRequested);
    void RunXRFrame();
    void UpdateDashboard(const core::VisualizationState &visuals);
    void SendHaptics(const std::vector<core::HapticRequest> &haptics);
    void PublishMode(const std::string &mode);

    Parts parts_;
    CommandQueue &commands_;
    Sink status_;
    Sink mode_;
    PluginStateMachine state_;
    core::FrameCoordinator frames_;
    std::atomic<bool> sessionRunning_{false};
    std::string startBlocked_;
    std::string lastMode_;

    // Requests drained from the queue this frame.
    bool checkRequested_ = false;
    bool startRequested_ = false;
    bool stopRequested_ = false;
    bool diagnosticRequested_ = false;
    bool continuousRequested_ = false;
    bool continuousStopRequested_ = false;

    // Render-thread state (formerly mixed with the atomics).
    bool viewInspectionAttempted_ = false;
    bool cameraCreationFailed_ = false;
    bool swapchainCreationFailed_ = false;
    bool continuousTestActive_ = false;
    bool continuousTestAnnounced_ = false;
    bool cameraUpdateFailed_ = false;
};
}
