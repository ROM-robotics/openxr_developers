#pragma once

#include <cmath>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "interfaces/ISimulatorDriver.hh"

namespace vr::test
{
// In-memory simulator: objects are spheres; commands are recorded.
class MockSimulatorDriver : public ISimulatorDriver
{
public:
    struct Object
    {
        gz::math::Pose3d pose;
        double radius = 0.5;
        bool interactive = true;
    };

    std::map<core::EntityId, Object> objects;
    std::vector<std::pair<core::EntityId, gz::math::Pose3d>> holds;
    std::vector<core::EntityId> releases;
    int pauses = 0;
    int resets = 0;
    core::VisualizationState visuals;

    RaycastHit Raycast(const gz::math::Pose3d &aim, double maxDistance) override
    {
        RaycastHit best;
        const auto dir = aim.Rot().RotateVector(gz::math::Vector3d::UnitX);
        for (const auto &[name, object] : objects)
        {
            const auto toCentre = object.pose.Pos() - aim.Pos();
            const double along = toCentre.Dot(dir);
            const double off2 = toCentre.SquaredLength() - along * along;
            const double r2 = object.radius * object.radius;
            if (along <= 0.0 || off2 > r2)
                continue;
            const double distance = along - std::sqrt(r2 - off2);
            if (distance > maxDistance)
                continue;
            if (!best || distance < best.distance)
                best = {name, distance};
        }
        return best;
    }
    std::optional<gz::math::Pose3d> EntityPose(
        const core::EntityId &entity) const override
    {
        const auto found = objects.find(entity);
        if (found == objects.end())
            return std::nullopt;
        return found->second.pose;
    }
    bool EntityExists(const core::EntityId &entity) const override
    {
        return objects.count(entity) > 0;
    }
    bool IsInteractive(const core::EntityId &entity) const override
    {
        const auto found = objects.find(entity);
        return found != objects.end() && found->second.interactive;
    }
    void HoldEntity(const core::EntityId &entity,
                    const gz::math::Pose3d &pose) override
    {
        holds.emplace_back(entity, pose);
    }
    void ReleaseEntity(const core::EntityId &entity) override
    {
        releases.push_back(entity);
    }
    void TogglePause() override { ++pauses; }
    void ResetWorld() override { ++resets; }
    void UpdateVisuals(const core::VisualizationState &state) override
    {
        visuals = state;
    }
};
}
