#pragma once

#include <string>

#include <gz/math/Pose3.hh>
#include <gz/rendering/RenderTypes.hh>

namespace vr::gazebo
{
// Casts a controller aim ray into the Gazebo GUI scene and returns the
// top-level (model) visual it hits first, with the distance in metres. Each
// model is tested by its oriented bounding box (see the .cc for why Ogre's
// RayQuery is not used). The VR visuals ("xr_" names: controllers, rays,
// highlight boxes) never block the ray; the ground plane ends it without a
// hit; anything beyond `maxDistance` is not hit.
class GazeboRaycast
{
public:
    struct Hit
    {
        gz::rendering::VisualPtr visual;
        double distance = -1.0;
        explicit operator bool() const { return visual != nullptr; }
    };

    static bool IsOwnVisual(const std::string &name)
    {
        return name.rfind("xr_", 0) == 0;
    }
    static bool IsIgnored(const std::string &name)
    {
        return IsOwnVisual(name) || name == "ground_plane";
    }

    void SetDebug(bool debug) { debug_ = debug; }
    bool Create(const gz::rendering::ScenePtr &scene);
    bool Ready(const gz::rendering::ScenePtr &scene) const
    {
        return scene_ && scene_ == scene;
    }
    void Reset();
    Hit Cast(const gz::math::Pose3d &aim, double maxDistance) const;

private:
    gz::rendering::ScenePtr scene_;
    bool debug_ = false;
};
}
