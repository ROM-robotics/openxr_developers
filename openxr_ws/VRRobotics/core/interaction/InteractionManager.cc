#include "core/interaction/InteractionManager.hh"

#include <iostream>

namespace vr::core
{
namespace
{
constexpr const char *kHandNames[2] = {"left", "right"};
}

std::array<InteractionManager::HandResult, 2> InteractionManager::Update(
    ISimulatorDriver &simulator,
    const std::array<ControllerMapper::HandWorld, 2> &hands, bool holding)
{
    std::array<HandResult, 2> results;

    // A selected model that left the scene cannot stay selected.
    if (!selected_.empty() && !holding && !simulator.EntityExists(selected_))
    {
        selected_.clear();
        std::cout << "[XRSelect] selected model is gone; selection cleared"
                  << std::endl;
    }

    for (unsigned int i = 0; i < 2; ++i)
    {
        auto &hand = hands_[i];
        auto &out = results[i];

        // The ray stops at any model, but only interactive ones are hovered.
        if (enabled_ && hands[i].aimVisible)
        {
            const auto hit = simulator.Raycast(hands[i].aim, maxRayDistance_);
            out.hitDistance = hit.distance;
            if (hit && simulator.IsInteractive(hit.entity))
                out.hovered = hit.entity;
        }

        if (out.hovered != hand.lastHover)
        {
            hand.lastHover = out.hovered;
            if (!out.hovered.empty())
            {
                std::cout << "[XRSelect] " << kHandNames[i] << " hover: "
                          << out.hovered << " (" << out.hitDistance << " m)"
                          << std::endl;
                events_.Publish({CoreEvent::Type::HoverBegan, i, out.hovered});
            }
            else
                std::cout << "[XRSelect] " << kHandNames[i] << " hover cleared"
                          << std::endl;
        }

        // A hidden controller must not change the selection.
        const float trigger = hands[i].aimVisible ? hands[i].trigger : 0.0f;
        hand.logic.Set(selected_);
        if (hand.logic.Update(out.hovered, trigger) && !holding)
        {
            selected_ = hand.logic.Selected();
            std::cout << "[XRSelect] " << kHandNames[i]
                      << (selected_.empty() ? " selection cleared"
                                            : " selected: " + selected_)
                      << std::endl;
            events_.Publish({CoreEvent::Type::SelectionChanged, i, selected_});
        }
    }
    return results;
}

void InteractionManager::UpdateState(const InteractionState::Facts &facts,
                                     double dt)
{
    const auto before = state_.Get();
    if (state_.Update(facts, dt))
    {
        const std::string text = std::string(InteractionState::Name(before)) +
            " -> " + InteractionState::Name(state_.Get());
        std::cout << "[XRState] " << text << std::endl;
        events_.Publish({CoreEvent::Type::StateChanged, 0, {}, text});
    }
}

void InteractionManager::Reset()
{
    hands_ = {};
    selected_.clear();
    state_ = {};
}
}
