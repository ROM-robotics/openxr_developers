#include "simulators/gazebo_harmonic/gui/GazeboScene.hh"

#include <iostream>

#include <gz/rendering/RenderEngine.hh>
#include <gz/rendering/RenderingIface.hh>
#include <gz/rendering/Scene.hh>
#include <gz/rendering/Visual.hh>

namespace vr::gazebo
{
bool GazeboScene::Ready() const
{
    return scene_ && scene_->IsInitialized() && scene_->RootVisual();
}

bool GazeboScene::Find()
{
    if (Ready())
        return true;
    scene_.reset();

    const auto engines = gz::rendering::loadedEngines();
    if (engines.size() == 1)
    {
        auto *engine = gz::rendering::engine(engines[0]);
        if (engine && engine->SceneCount() == 1)
        {
            auto candidate = engine->SceneByIndex(0);
            if (candidate && candidate->IsInitialized() &&
                candidate->RootVisual())
            {
                scene_ = candidate;
                waitReported_ = false;
                std::cout << "[XRCamera] Gazebo Scene Ready\n"
                          << "Rendering Engine: " << engines[0]
                          << "\nScene Name: " << scene_->Name()
                          << "\nRoot Visual: Available" << std::endl;
                return true;
            }
        }
    }
    if (!waitReported_)
    {
        std::cerr << "[XRCamera] Waiting for exactly one initialized "
                     "render engine and scene" << std::endl;
        waitReported_ = true;
    }
    return false;
}

void GazeboScene::Reset()
{
    scene_.reset();
    waitReported_ = false;
}
}
