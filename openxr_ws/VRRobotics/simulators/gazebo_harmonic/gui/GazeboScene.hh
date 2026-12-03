#pragma once

#include <gz/rendering/RenderTypes.hh>

namespace vr::gazebo
{
// The Gazebo GUI scene (Ogre2) shared by the stereo camera, the ray queries
// and the VR visuals. Render thread only.
class GazeboScene
{
public:
    // Finds exactly one initialised render engine and scene. Cheap when the
    // scene is already known.
    bool Find();
    bool Ready() const;
    const gz::rendering::ScenePtr &Get() const { return scene_; }
    void Reset();

private:
    gz::rendering::ScenePtr scene_;
    bool waitReported_ = false;
};
}
