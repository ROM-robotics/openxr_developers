#include "simulators/gazebo_harmonic/gui/GazeboDriver.hh"

#include <gz/rendering/Scene.hh>
#include <gz/rendering/Visual.hh>

namespace vr::gazebo
{
GazeboDriver::GazeboDriver(GazeboScene &scene,
                           std::shared_ptr<GazeboTransport> transport)
    : scene_(scene), transport_(std::move(transport))
{
}

void GazeboDriver::BeginFrame()
{
    if (transport_)
    {
        transport_->Connect();
        snapshot_ = transport_->TakeSnapshot();
    }
    // The controller's own ray must not block the object ray query.
    visualization_.HideControllers();
}

void GazeboDriver::Flush()
{
    std::vector<Command> commands;
    commands.swap(pending_);
    if (!transport_)
        return;
    for (const auto &command : commands)
    {
        switch (command.type)
        {
            case Command::Type::Hold:
                transport_->HoldObject(command.entity, command.pose);
                break;
            case Command::Type::Release:
                transport_->ReleaseObject(command.entity);
                break;
            case Command::Type::Pause:
                transport_->TogglePause();
                break;
            case Command::Type::Reset:
                transport_->ResetWorld();
                break;
        }
    }
}

void GazeboDriver::Reset()
{
    visualization_.Reset();
    raycast_.Reset();
    pending_.clear();
}

RaycastHit GazeboDriver::Raycast(const gz::math::Pose3d &aim,
                                 double maxDistance)
{
    if (!scene_.Ready())
        return {};
    if (!raycast_.Ready(scene_.Get()) && !raycast_.Create(scene_.Get()))
        return {};
    const auto hit = raycast_.Cast(aim, maxDistance);
    if (!hit)
        return {};
    return {hit.visual->Name(), hit.distance};
}

std::optional<gz::math::Pose3d> GazeboDriver::EntityPose(
    const core::EntityId &entity) const
{
    if (!scene_.Ready())
        return std::nullopt;
    const auto visual = scene_.Get()->VisualByName(entity);
    if (!visual)
        return std::nullopt;
    return visual->WorldPose();
}

bool GazeboDriver::EntityExists(const core::EntityId &entity) const
{
    return scene_.Ready() && scene_.Get()->VisualByName(entity) != nullptr;
}

bool GazeboDriver::IsInteractive(const core::EntityId &entity) const
{
    return snapshot_.IsEligible(entity);
}

void GazeboDriver::HoldEntity(const core::EntityId &entity,
                              const gz::math::Pose3d &pose)
{
    pending_.push_back({Command::Type::Hold, entity, pose});
}

void GazeboDriver::ReleaseEntity(const core::EntityId &entity)
{
    pending_.push_back({Command::Type::Release, entity, {}});
}

void GazeboDriver::TogglePause()
{
    pending_.push_back({Command::Type::Pause, {}, {}});
}

void GazeboDriver::ResetWorld()
{
    pending_.push_back({Command::Type::Reset, {}, {}});
}

void GazeboDriver::UpdateVisuals(const core::VisualizationState &state)
{
    if (scene_.Ready())
        visualization_.Update(scene_.Get(), state);
}
}
