#include "XRInteractionManager.hh"

#include <algorithm>
#include <iostream>

#include <gz/math/Color.hh>
#include <gz/rendering/Geometry.hh>
#include <gz/rendering/Material.hh>
#include <gz/rendering/Scene.hh>
#include <gz/rendering/Visual.hh>

namespace
{
constexpr const char *kHandNames[2] = {"left", "right"};

gz::rendering::VisualPtr MakeHighlight(
    const gz::rendering::ScenePtr &scene, const std::string &name,
    const gz::rendering::MaterialPtr &material)
{
    auto visual = scene->CreateVisual(name);
    auto box = scene->CreateBox();
    if (!visual || !box)
        return nullptr;
    visual->AddGeometry(box);
    visual->SetMaterial(material);
    visual->SetWireframe(true);
    visual->SetVisible(false);
    scene->RootVisual()->AddChild(visual);
    return visual;
}

gz::rendering::MaterialPtr MakeMaterial(
    const gz::rendering::ScenePtr &scene, const std::string &name,
    const gz::math::Color &color)
{
    auto material = scene->CreateMaterial(name);
    if (!material)
        return nullptr;
    material->SetDiffuse(color);
    material->SetEmissive(color);
    material->SetCastShadows(false);
    return material;
}
}

bool XRInteractionManager::Create(const gz::rendering::ScenePtr &scene)
{
    hoverMaterial_ = MakeMaterial(scene, "xr_highlight_hover",
                                  {1.0f, 0.9f, 0.1f, 1.0f});
    selectMaterial_ = MakeMaterial(scene, "xr_highlight_select",
                                   {0.1f, 1.0f, 0.3f, 1.0f});
    grabMaterial_ = MakeMaterial(scene, "xr_highlight_grab",
                                 {0.1f, 0.9f, 1.0f, 1.0f});
    if (!raycast_.Create(scene) || !hoverMaterial_ || !selectMaterial_ ||
        !grabMaterial_)
    {
        std::cerr << "[XRSelect] Ray query or material creation failed"
                  << std::endl;
        return false;
    }
    selectBox_ = MakeHighlight(scene, "xr_select_selected", selectMaterial_);
    grabBox_ = MakeHighlight(scene, "xr_select_grabbed", grabMaterial_);
    for (unsigned int i = 0; i < 2; ++i)
    {
        hands_[i].hoverBox = MakeHighlight(
            scene, std::string("xr_select_") + kHandNames[i] + "_hover",
            hoverMaterial_);
    }
    if (!selectBox_ || !grabBox_ || !hands_[0].hoverBox || !hands_[1].hoverBox)
    {
        std::cerr << "[XRSelect] Highlight creation failed" << std::endl;
        return false;
    }
    scene_ = scene;
    std::cout << "[XRSelect] Aim ray interaction ready (max ray distance "
              << raycast_.MaxDistance() << " m)" << std::endl;
    return true;
}

void XRInteractionManager::Highlight(const gz::rendering::VisualPtr &box,
                                     const gz::rendering::VisualPtr &target)
{
    if (!target)
    {
        box->SetVisible(false);
        return;
    }
    const auto bounds = target->BoundingBox();
    const auto size = bounds.Size();
    box->SetWorldPose(gz::math::Pose3d(bounds.Center(),
                                       gz::math::Quaterniond::Identity));
    // A small margin keeps the wireframe from z-fighting with the object.
    constexpr double kMargin = 0.04;
    box->SetLocalScale(std::max(size.X(), 0.01) + kMargin,
                       std::max(size.Y(), 0.01) + kMargin,
                       std::max(size.Z(), 0.01) + kMargin);
    box->SetVisible(true);
}

std::array<XRInteractionManager::HandResult, 2> XRInteractionManager::Update(
    const gz::rendering::ScenePtr &scene,
    const std::array<XRControllerMapper::HandWorld, 2> &hands)
{
    std::array<HandResult, 2> results;
    if (!scene || !scene->IsInitialized() || !scene->RootVisual())
        return results;
    if (scene_ != scene)
    {
        Reset();
        if (!Create(scene))
        {
            Reset();
            return results;
        }
    }

    const auto now = std::chrono::steady_clock::now();
    const double dt = lastUpdate_.time_since_epoch().count() == 0
        ? 0.0 : std::chrono::duration<double>(now - lastUpdate_).count();
    lastUpdate_ = now;

    // A selected model that left the scene cannot stay selected.
    if (!selected_.empty() && !scene_->VisualByName(selected_) &&
        !objectGrab_.Holding(0) && !objectGrab_.Holding(1))
    {
        selected_.clear();
        std::cout << "[XRSelect] selected model is gone; selection cleared"
                  << std::endl;
    }

    std::array<gz::rendering::VisualPtr, 2> hovered;
    for (unsigned int i = 0; i < 2; ++i)
    {
        auto &hand = hands_[i];
        auto &out = results[i];

        // The ray stops at any model, but only eligible ones are hovered.
        if (hands[i].aimVisible)
        {
            const auto hit = raycast_.Cast(hands[i].aim);
            out.hitDistance = hit.distance;
            if (hit && (!eligible_ || eligible_(hit.visual->Name())))
                hovered[i] = hit.visual;
        }
        out.hovered = hovered[i] ? hovered[i]->Name() : std::string();

        if (out.hovered != hand.lastHover)
        {
            hand.lastHover = out.hovered;
            if (!out.hovered.empty())
            {
                std::cout << "[XRSelect] " << kHandNames[i] << " hover: "
                          << out.hovered << " (" << out.hitDistance << " m)"
                          << std::endl;
                Pulse(i, 0.15f, 0.03f);
            }
            else
                std::cout << "[XRSelect] " << kHandNames[i] << " hover cleared"
                          << std::endl;
        }

        // Selection is shared by both hands; the one whose trigger is pressed
        // changes it. It stays put while an object is held.
        // A hidden controller must not change the selection.
        const float trigger = hands[i].aimVisible ? hands[i].trigger : 0.0f;
        hand.logic.Set(selected_);
        if (hand.logic.Update(out.hovered, trigger) &&
            !objectGrab_.Holding(0) && !objectGrab_.Holding(1))
        {
            selected_ = hand.logic.Selected();
            std::cout << "[XRSelect] " << kHandNames[i]
                      << (selected_.empty() ? " selection cleared"
                                            : " selected: " + selected_)
                      << std::endl;
            Pulse(i, selected_.empty() ? 0.25f : 0.5f, 0.05f);
        }
    }

    for (unsigned int i = 0; i < 2; ++i)
    {
        auto &hand = hands_[i];

        // Only the selected model can be grabbed, and not when the other hand
        // already holds it; the press is then consumed.
        std::string target = selected_;
        if (objectGrab_.HolderOf(target) >= 0 &&
            objectGrab_.HolderOf(target) != static_cast<int>(i))
            target.clear();

        const auto event = hand.grab.Update(
            hands[i].squeeze, hands[i].gripVisible, target);
        if (event == XRGrabLogic::Event::Began)
        {
            const auto visual = scene_->VisualByName(hand.grab.Target());
            if (visual && objectGrab_.Begin(i, hand.grab.Target(),
                                            hands[i].grip,
                                            visual->WorldPose()))
            {
                std::cout << "[XRGrab] " << kHandNames[i]
                          << " grabbed: " << hand.grab.Target() << std::endl;
                Pulse(i, 0.9f, 0.08f);
            }
            else
                hand.grab.Cancel();
        }
        else if (event == XRGrabLogic::Event::Ended && objectGrab_.Holding(i))
        {
            const std::string model = objectGrab_.Model(i);
            objectGrab_.End(i);
            // Without tracking no release is sent: the server notices that the
            // hold messages stopped and lets go with zero velocity.
            const bool tracked = hands[i].gripVisible;
            if (tracked && releaseSink_)
                releaseSink_(model);
            std::cout << "[XRGrab] " << kHandNames[i] << " released: "
                      << model << (tracked ? "" : " (tracking lost)")
                      << std::endl;
            Pulse(i, 0.3f, 0.05f);
        }

        if (objectGrab_.Holding(i))
        {
            results[i].grabbed = objectGrab_.Model(i);
            if (poseSink_)
                poseSink_(results[i].grabbed,
                          *objectGrab_.Target(i, hands[i].grip));
        }
        results[i].selected = selected_;
    }

    XRInteractionState::Facts facts;
    facts.hovering = hovered[0] || hovered[1];
    facts.selected = !selected_.empty();
    for (unsigned int i = 0; i < 2; ++i)
    {
        facts.grabbed = facts.grabbed || objectGrab_.Holding(i);
        facts.moved = facts.moved || objectGrab_.Moved(i, hands[i].grip);
    }
    const auto before = state_.Get();
    if (state_.Update(facts, dt))
        std::cout << "[XRState] " << XRInteractionState::Name(before) << " -> "
                  << XRInteractionState::Name(state_.Get()) << std::endl;

    const std::string held = results[0].grabbed.empty() ? results[1].grabbed
                                                        : results[0].grabbed;
    const auto selectedVisual =
        selected_.empty() ? nullptr : scene_->VisualByName(selected_);
    Highlight(selectBox_, held.empty() ? selectedVisual : nullptr);
    Highlight(grabBox_,
              held.empty() ? nullptr : scene_->VisualByName(held));
    for (unsigned int i = 0; i < 2; ++i)
    {
        Highlight(hands_[i].hoverBox,
                  results[i].hovered == selected_ ? nullptr : hovered[i]);
    }
    return results;
}

void XRInteractionManager::Reset()
{
    if (scene_ && scene_->IsInitialized())
    {
        for (auto *visual : {&selectBox_, &grabBox_, &hands_[0].hoverBox,
                             &hands_[1].hoverBox})
        {
            if (*visual)
                scene_->DestroyVisual(*visual);
        }
        for (auto *material :
             {&hoverMaterial_, &selectMaterial_, &grabMaterial_})
        {
            if (*material)
                scene_->DestroyMaterial(*material);
        }
    }
    hands_ = {};
    objectGrab_.Clear();
    state_ = {};
    selected_.clear();
    selectBox_.reset();
    grabBox_.reset();
    hoverMaterial_.reset();
    selectMaterial_.reset();
    grabMaterial_.reset();
    raycast_.Reset();
    scene_.reset();
    lastUpdate_ = {};
}
