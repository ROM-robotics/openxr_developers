#include "core/grasping/GraspingManager.hh"

#include <iostream>

namespace vr::core
{
namespace
{
constexpr const char *kHandNames[2] = {"left", "right"};
}

std::array<EntityId, 2> GraspingManager::Update(
    ISimulatorDriver &simulator,
    const std::array<ControllerMapper::HandWorld, 2> &hands,
    const EntityId &selected)
{
    std::array<EntityId, 2> held;
    for (unsigned int i = 0; i < 2; ++i)
    {
        auto &grab = grab_[i];

        // Not when the other hand already holds it; the press is consumed.
        EntityId target = enabled_ ? selected : EntityId();
        if (objectGrab_.HolderOf(target) >= 0 &&
            objectGrab_.HolderOf(target) != static_cast<int>(i))
            target.clear();

        const auto event =
            grab.Update(hands[i].squeeze, hands[i].gripVisible, target);
        if (event == GrabLogic::Event::Began)
        {
            const auto pose = simulator.EntityPose(grab.Target());
            if (pose && objectGrab_.Begin(i, grab.Target(), hands[i].grip, *pose))
            {
                std::cout << "[XRGrab] " << kHandNames[i]
                          << " grabbed: " << grab.Target() << std::endl;
                events_.Publish({CoreEvent::Type::GrabBegan, i, grab.Target()});
            }
            else
                grab.Cancel();
        }
        else if (event == GrabLogic::Event::Ended && objectGrab_.Holding(i))
        {
            const EntityId model = objectGrab_.Model(i);
            objectGrab_.End(i);
            const bool tracked = hands[i].gripVisible;
            if (tracked)
                simulator.ReleaseEntity(model);
            std::cout << "[XRGrab] " << kHandNames[i] << " released: "
                      << model << (tracked ? "" : " (tracking lost)")
                      << std::endl;
            CoreEvent ended{CoreEvent::Type::GrabEnded, i, model};
            ended.tracked = tracked;
            events_.Publish(ended);
        }

        if (objectGrab_.Holding(i))
        {
            held[i] = objectGrab_.Model(i);
            simulator.HoldEntity(held[i], *objectGrab_.Target(i, hands[i].grip));
        }
    }
    return held;
}

bool GraspingManager::Moved(
    const std::array<ControllerMapper::HandWorld, 2> &hands) const
{
    return objectGrab_.Moved(0, hands[0].grip) ||
           objectGrab_.Moved(1, hands[1].grip);
}

void GraspingManager::Reset()
{
    grab_ = {};
    objectGrab_.Clear();
}
}
