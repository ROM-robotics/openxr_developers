#pragma once

#include <optional>

#include <gz/math/Pose3.hh>

#include "core/types/EntityId.hh"
#include "core/visualization/VisualizationState.hh"

namespace vr
{
struct RaycastHit
{
    core::EntityId entity;  // top-level object hit first (empty = none)
    double distance = -1.0;
    explicit operator bool() const { return !entity.empty(); }
};

// What the core needs from a simulator, at interaction level only (ray query,
// object pose, hold/release, pause, reset, visual feedback). Rendering of the
// stereo images is simulator-specific and is not part of this interface.
//
// Thread rule: every call comes from the render thread. World commands must
// not block it: an implementation queues them and sends them asynchronously
// (the Gazebo driver publishes after xrEndFrame).
class ISimulatorDriver
{
public:
    virtual ~ISimulatorDriver() = default;

    // Scene queries.
    virtual RaycastHit Raycast(const gz::math::Pose3d &aim,
                               double maxDistance) = 0;
    virtual std::optional<gz::math::Pose3d> EntityPose(
        const core::EntityId &entity) const = 0;
    virtual bool EntityExists(const core::EntityId &entity) const = 0;
    // Whether the object may be selected and grabbed (it still blocks rays).
    virtual bool IsInteractive(const core::EntityId &entity) const = 0;

    // World commands.
    virtual void HoldEntity(const core::EntityId &entity,
                            const gz::math::Pose3d &pose) = 0;
    virtual void ReleaseEntity(const core::EntityId &entity) = 0;
    virtual void TogglePause() = 0;
    virtual void ResetWorld() = 0;

    // Visual feedback (controllers, rays, highlights).
    virtual void UpdateVisuals(const core::VisualizationState &state) = 0;
};
}
