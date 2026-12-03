#include "simulators/gazebo_harmonic/gui/GazeboRaycast.hh"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>

#include <gz/math/AxisAlignedBox.hh>
#include <gz/rendering/Scene.hh>
#include <gz/rendering/Visual.hh>

namespace vr::gazebo
{
namespace
{
// gz-sim tags every visual it creates for a simulation entity with this key.
constexpr const char *kEntityKey = "gazebo-entity";

// Ray vs box in the box's own frame (slab method). Returns the entry
// distance (0 when the ray starts inside), or false when it misses.
bool IntersectBox(const gz::math::Vector3d &origin,
                  const gz::math::Vector3d &direction,
                  const gz::math::AxisAlignedBox &box, double &distance)
{
    constexpr double kPad = 1e-4;  // planes have zero thickness
    double tMin = 0.0;
    double tMax = std::numeric_limits<double>::infinity();
    for (int axis = 0; axis < 3; ++axis)
    {
        const double o = origin[axis];
        const double d = direction[axis];
        const double lo = box.Min()[axis] - kPad;
        const double hi = box.Max()[axis] + kPad;
        if (std::abs(d) < 1e-12)
        {
            if (o < lo || o > hi)
                return false;
            continue;
        }
        double t0 = (lo - o) / d;
        double t1 = (hi - o) / d;
        if (t0 > t1)
            std::swap(t0, t1);
        tMin = std::max(tMin, t0);
        tMax = std::min(tMax, t1);
        if (tMin > tMax)
            return false;
    }
    distance = tMin;
    return true;
}
}

bool GazeboRaycast::Create(const gz::rendering::ScenePtr &scene)
{
    scene_ = scene && scene->RootVisual() ? scene : nullptr;
    return scene_ != nullptr;
}

void GazeboRaycast::Reset()
{
    scene_.reset();
}

GazeboRaycast::Hit GazeboRaycast::Cast(const gz::math::Pose3d &aim,
                                       double maxDistance) const
{
    // Ogre2's RayQuery reports distances in the hit mesh's scaled local
    // units (a 0.15 m box hit 0.925 m away reads 6.17), so small objects
    // lose against large ones such as the table under them. The ray is
    // therefore tested here against each model's oriented bounding box, in
    // metres.
    Hit hit;
    if (!scene_)
        return hit;
    const auto root = scene_->RootVisual();
    const auto direction = aim.Rot().RotateVector(gz::math::Vector3d::UnitX);

    // Only simulation models are targets; GUI helpers (selection boxes,
    // markers, grids) are skipped. Scenes without entity tags (tests) treat
    // every top-level visual as a model.
    std::vector<gz::rendering::VisualPtr> models;
    bool tagged = false;
    for (unsigned int i = 0; i < root->ChildCount(); ++i)
    {
        auto visual =
            std::dynamic_pointer_cast<gz::rendering::Visual>(root->ChildByIndex(i));
        if (!visual || IsOwnVisual(visual->Name()))
            continue;
        tagged = tagged || visual->HasUserData(kEntityKey);
        models.push_back(visual);
    }

    double best = std::numeric_limits<double>::infinity();
    gz::rendering::VisualPtr bestVisual;
    for (const auto &visual : models)
    {
        if (tagged && !visual->HasUserData(kEntityKey))
            continue;
        const auto box = visual->LocalBoundingBox();
        if (box.Min().X() > box.Max().X())
            continue;  // no geometry
        const auto pose = visual->WorldPose();
        const auto localOrigin = pose.Rot().RotateVectorReverse(aim.Pos() - pose.Pos());
        const auto localDirection = pose.Rot().RotateVectorReverse(direction);
        double distance = 0.0;
        if (IntersectBox(localOrigin, localDirection, box, distance) &&
            distance < best)
        {
            best = distance;
            bestVisual = visual;
        }
    }

    if (debug_)
        std::cout << "[XRSelect] ray hit distance="
                  << (bestVisual ? best : -1.0) << " visual="
                  << (bestVisual ? bestVisual->Name() : std::string("<none>"))
                  << std::endl;
    if (!bestVisual || IsIgnored(bestVisual->Name()) || best > maxDistance)
        return hit;
    hit.visual = bestVisual;
    hit.distance = best;
    return hit;
}
}
