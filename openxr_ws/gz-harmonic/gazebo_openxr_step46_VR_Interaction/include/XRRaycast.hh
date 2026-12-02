#pragma once

#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>

#include <gz/math/Pose3.hh>
#include <gz/rendering/RayQuery.hh>
#include <gz/rendering/RenderTypes.hh>
#include <gz/rendering/Scene.hh>
#include <gz/rendering/Visual.hh>

// Casts a controller aim ray into the Gazebo GUI scene and returns the
// top-level (model) visual it hits first.
//
// The controller ray, tip and highlight boxes ("xr_" visuals) are scene
// objects too and never block the ray. The ground plane ends the ray without
// a hit. Anything beyond the maximum distance is not hit.
class XRRaycast
{
public:
    struct Hit
    {
        gz::rendering::VisualPtr visual;
        double distance = -1.0;
        explicit operator bool() const { return visual != nullptr; }
    };

    static constexpr double kDefaultMaxDistance = 10.0;

    XRRaycast()
    {
        // GZ_OPENXR_RAY_DISTANCE overrides the default (metres).
        if (const char *env = std::getenv("GZ_OPENXR_RAY_DISTANCE"))
            SetMaxDistance(std::atof(env));
    }

    static bool IsOwnVisual(const std::string &name)
    {
        return name.rfind("xr_", 0) == 0;
    }
    static bool IsIgnored(const std::string &name)
    {
        return IsOwnVisual(name) || name == "ground_plane";
    }

    void SetMaxDistance(double metres)
    {
        if (metres > 0.0)
            maxDistance_ = metres;
    }
    double MaxDistance() const { return maxDistance_; }

    bool Create(const gz::rendering::ScenePtr &scene)
    {
        query_ = scene->CreateRayQuery();
        scene_ = query_ ? scene : nullptr;
        return query_ != nullptr;
    }
    void Reset()
    {
        query_.reset();
        scene_.reset();
    }

    Hit Cast(const gz::math::Pose3d &aim) const
    {
        static const bool debug =
            std::getenv("GZ_OPENXR_SELECT_DEBUG") != nullptr;
        Hit hit;
        if (!query_ || !scene_)
            return hit;
        const auto direction =
            aim.Rot().RotateVector(gz::math::Vector3d::UnitX);
        const auto rootId = scene_->RootVisual()->Id();

        // The ray continues past each "xr_" visual it meets.
        auto origin = aim.Pos();
        double travelled = 0.0;
        constexpr int kMaxOwnHits = 12;
        constexpr double kStep = 0.01;
        for (int hop = 0; hop < kMaxOwnHits; ++hop)
        {
            query_->SetOrigin(origin);
            query_->SetDirection(direction);
            const auto result = query_->ClosestPoint();
            auto visual =
                result ? scene_->VisualById(result.objectId) : nullptr;
            if (debug)
            {
                std::cout << "[XRSelect] ray hit distance=" << result.distance
                          << " id=" << result.objectId << " visual="
                          << (visual ? visual->Name() : std::string("<none>"))
                          << std::endl;
            }
            if (!visual)
                return hit;

            while (visual->HasParent())
            {
                auto parent = std::dynamic_pointer_cast<gz::rendering::Visual>(
                    visual->Parent());
                if (!parent || parent->Id() == rootId)
                    break;
                visual = parent;
            }
            if (IsOwnVisual(visual->Name()))
            {
                const double step = result.distance + kStep;
                origin += direction * step;
                travelled += step;
                continue;
            }
            const double distance = travelled + result.distance;
            if (IsIgnored(visual->Name()) || distance > maxDistance_)
                return hit;
            hit.visual = visual;
            hit.distance = distance;
            return hit;
        }
        return hit;
    }

private:
    gz::rendering::ScenePtr scene_;
    gz::rendering::RayQueryPtr query_;
    double maxDistance_ = kDefaultMaxDistance;
};
