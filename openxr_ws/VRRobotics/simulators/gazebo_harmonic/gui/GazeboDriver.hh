#pragma once

#include <memory>
#include <string>
#include <vector>

#include "interfaces/ISimulatorDriver.hh"
#include "simulators/gazebo_harmonic/gui/GazeboRaycast.hh"
#include "simulators/gazebo_harmonic/gui/GazeboScene.hh"
#include "simulators/gazebo_harmonic/gui/GazeboTransport.hh"
#include "simulators/gazebo_harmonic/gui/GazeboVisualization.hh"

namespace vr::gazebo
{
// ISimulatorDriver for Gazebo Harmonic, GUI-process side. Scene queries and
// visuals use the GUI scene (Ogre2); world commands go to the server
// process over gz-transport. Render thread only.
class GazeboDriver : public ISimulatorDriver
{
public:
    // `transport` may be null (no gz-transport, e.g. rendering tests): every
    // object is then interactive and world commands are dropped.
    GazeboDriver(GazeboScene &scene, std::shared_ptr<GazeboTransport> transport);

    void SetRaycastDebug(bool debug) { raycast_.SetDebug(debug); }
    void SetSelectionColor(const std::string &name)
    {
        visualization_.SetSelectionColor(GazeboVisualization::NamedColor(name));
    }

    // Start of a VR frame: world discovery, transport snapshot, and own
    // controller visuals hidden before the ray queries.
    void BeginFrame();
    // After xrEndFrame: sends the queued hold/release/pause/reset.
    void Flush();
    void Reset();

    RaycastHit Raycast(const gz::math::Pose3d &aim, double maxDistance) override;
    std::optional<gz::math::Pose3d> EntityPose(
        const core::EntityId &entity) const override;
    bool EntityExists(const core::EntityId &entity) const override;
    bool IsInteractive(const core::EntityId &entity) const override;
    void HoldEntity(const core::EntityId &entity,
                    const gz::math::Pose3d &pose) override;
    void ReleaseEntity(const core::EntityId &entity) override;
    void TogglePause() override;
    void ResetWorld() override;
    void UpdateVisuals(const core::VisualizationState &state) override;

    GazeboTransport *Transport() const { return transport_.get(); }

private:
    struct Command
    {
        enum class Type { Hold, Release, Pause, Reset } type;
        core::EntityId entity;
        gz::math::Pose3d pose;
    };

    GazeboScene &scene_;
    std::shared_ptr<GazeboTransport> transport_;
    GazeboTransport::Snapshot snapshot_;
    GazeboRaycast raycast_;
    GazeboVisualization visualization_;
    std::vector<Command> pending_;
};
}
