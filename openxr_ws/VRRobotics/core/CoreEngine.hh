#pragma once

#include <array>
#include <optional>
#include <string>
#include <vector>

#include <gz/math/Pose3.hh>

#include "core/controller/ControllerManager.hh"
#include "core/events/EventBus.hh"
#include "core/grasping/GraspingManager.hh"
#include "core/haptics/HapticManager.hh"
#include "core/interaction/InteractionManager.hh"
#include "core/locomotion/LocomotionManager.hh"
#include "core/tracking/TrackingOrigin.hh"
#include "core/tracking/WorldAnchor.hh"
#include "core/types/EyeView.hh"
#include "core/types/InputFrame.hh"
#include "core/visualization/VisualizationManager.hh"
#include "interfaces/ISimulatorDriver.hh"

namespace vr::core
{
class HmdCalibration;

// Feature switches and tuning taken from the profile (config/Settings).
struct CoreSettings
{
    bool controller = true;
    bool interaction = true;
    bool grasping = true;
    bool locomotion = true;
    bool haptic = true;
    double rayDistance = InteractionManager::kDefaultMaxRayDistance;
    LocomotionManager::Settings locomotionSettings;
    DashboardMode dashboard = DashboardMode::Wrist;
};

struct CoreFrameResult
{
    std::optional<gz::math::Pose3d> trackingToWorld;
    std::array<gz::math::Pose3d, 2> eyeWorld{};
    VisualizationState visuals;
    std::vector<HapticRequest> haptics;
};

// Hardware-, simulator- and OS-independent VR logic for one frame:
//   input -> actions -> recenter -> locomotion -> eye poses ->
//   pointing/selection -> grasping -> interaction state -> visuals/haptics.
// Render thread only, no locks (thread rule 7).
class CoreEngine
{
public:
    CoreEngine();
    CoreEngine(const CoreEngine &) = delete;
    CoreEngine &operator=(const CoreEngine &) = delete;

    void Configure(const CoreSettings &settings);
    void SetCalibration(HmdCalibration *calibration)
    {
        calibration_ = calibration;
    }

    // A frame with tracked eye views (tracking space).
    CoreFrameResult Update(ISimulatorDriver &simulator,
                           const InputFrame &input,
                           const std::array<EyeView, 2> &eyes, double now);

    // Tracking was lost: controllers are hidden and held objects are dropped
    // without a release message.
    CoreFrameResult HideControllers(ISimulatorDriver &simulator, double now);

    void RequestRecenter() { tracking_.RequestRecenter(); }
    std::optional<gz::math::Pose3d> TrackingToWorld() const
    {
        return tracking_.TrackingToWorld(anchor_);
    }
    std::string ModeName() const;
    void Reset();

    EventBus &Events() { return events_; }
    ControllerManager &Controller() { return controller_; }
    InteractionManager &Interaction() { return interaction_; }
    GraspingManager &Grasping() { return grasping_; }
    LocomotionManager &Locomotion() { return locomotion_; }
    VisualizationManager &Visualization() { return visualization_; }
    WorldAnchor &Anchor() { return anchor_; }

private:
    void HandlePresses(ISimulatorDriver &simulator,
                       const std::vector<ControllerManager::Press> &presses);
    CoreFrameResult Interact(
        ISimulatorDriver &simulator,
        const std::array<ControllerMapper::HandWorld, 2> &hands, double now);

    EventBus events_;
    HapticManager haptics_;
    ControllerManager controller_;
    InteractionManager interaction_;
    GraspingManager grasping_;
    LocomotionManager locomotion_;
    VisualizationManager visualization_;
    TrackingOrigin tracking_;
    WorldAnchor anchor_;
    CoreSettings settings_;
    HmdCalibration *calibration_ = nullptr;
    double lastInteraction_ = -1.0;
};
}
