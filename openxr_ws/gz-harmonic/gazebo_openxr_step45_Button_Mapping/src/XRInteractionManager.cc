#include "XRInteractionManager.hh"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <memory>

#include <gz/math/AxisAlignedBox.hh>
#include <gz/math/Color.hh>
#include <gz/rendering/Geometry.hh>
#include <gz/rendering/Material.hh>
#include <gz/rendering/RayQuery.hh>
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

bool XRInteractionManager::IsOwnVisual(const std::string &name)
{
    return name.rfind("xr_", 0) == 0;
}

bool XRInteractionManager::IsIgnored(const std::string &name)
{
    return IsOwnVisual(name) || name == "ground_plane";
}

bool XRInteractionManager::Create(const gz::rendering::ScenePtr &scene)
{
    ray_ = scene->CreateRayQuery();
    hoverMaterial_ = MakeMaterial(scene, "xr_highlight_hover",
                                  {1.0f, 0.9f, 0.1f, 1.0f});
    selectMaterial_ = MakeMaterial(scene, "xr_highlight_select",
                                   {0.1f, 1.0f, 0.3f, 1.0f});
    if (!ray_ || !hoverMaterial_ || !selectMaterial_)
    {
        std::cerr << "[XRSelect] Ray query or material creation failed"
                  << std::endl;
        return false;
    }
    for (unsigned int i = 0; i < 2; ++i)
    {
        const std::string prefix = std::string("xr_select_") + kHandNames[i];
        hands_[i].hoverBox = MakeHighlight(scene, prefix + "_hover",
                                           hoverMaterial_);
        hands_[i].selectBox = MakeHighlight(scene, prefix + "_selected",
                                            selectMaterial_);
        if (!hands_[i].hoverBox || !hands_[i].selectBox)
        {
            std::cerr << "[XRSelect] Highlight creation failed" << std::endl;
            return false;
        }
    }
    scene_ = scene;
    std::cout << "[XRSelect] Aim ray selection ready" << std::endl;
    return true;
}

gz::rendering::VisualPtr XRInteractionManager::Cast(
    const gz::math::Pose3d &aim, double &distance)
{
    distance = -1.0;
    static const bool debug = std::getenv("GZ_OPENXR_SELECT_DEBUG") != nullptr;
    const auto direction =
        aim.Rot().RotateVector(gz::math::Vector3d::UnitX);
    const auto rootId = scene_->RootVisual()->Id();

    // The controller ray, tip and highlight boxes are scene visuals too, and
    // the highlight surrounds the very object being aimed at. They must never
    // block the query, so the ray continues past each of them.
    auto origin = aim.Pos();
    double travelled = 0.0;
    constexpr int kMaxOwnHits = 12;
    constexpr double kStep = 0.01;
    for (int hop = 0; hop < kMaxOwnHits; ++hop)
    {
        ray_->SetOrigin(origin);
        ray_->SetDirection(direction);
        const auto result = ray_->ClosestPoint();
        auto visual = result ? scene_->VisualById(result.objectId) : nullptr;
        if (debug)
        {
            std::cout << "[XRSelect] ray hit distance=" << result.distance
                      << " id=" << result.objectId << " visual="
                      << (visual ? visual->Name() : std::string("<none>"))
                      << std::endl;
        }
        if (!visual)
            return nullptr;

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
        if (IsIgnored(visual->Name()))
            return nullptr;
        distance = travelled + result.distance;
        return visual;
    }
    return nullptr;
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

    for (unsigned int i = 0; i < 2; ++i)
    {
        auto &hand = hands_[i];
        auto &out = results[i];

        gz::rendering::VisualPtr hovered;
        if (hands[i].aimVisible)
            hovered = Cast(hands[i].aim, out.hitDistance);
        out.hovered = hovered ? hovered->Name() : std::string();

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

        // A hidden controller must not change the selection.
        const float trigger = hands[i].aimVisible ? hands[i].trigger : 0.0f;
        if (hand.logic.Update(out.hovered, trigger))
        {
            const auto &selected = hand.logic.Selected();
            std::cout << "[XRSelect] " << kHandNames[i]
                      << (selected.empty() ? " selection cleared"
                                           : " selected: " + selected)
                      << std::endl;
            Pulse(i, selected.empty() ? 0.25f : 0.5f, 0.05f);
        }
        out.selected = hand.logic.Selected();

        // Grab the hovered object, or the selected one when nothing is hovered.
        const std::string &grabTarget =
            !out.hovered.empty() ? out.hovered : out.selected;
        const auto grabEvent = hand.grab.Update(
            hands[i].squeeze, hands[i].gripVisible, grabTarget);
        if (grabEvent == XRGrabLogic::Event::Began)
        {
            const auto grabbed = scene_->VisualByName(hand.grab.Target());
            hand.grabValid = grabbed != nullptr;
            if (grabbed)
            {
                // Keep the object's pose relative to the grip so it follows
                // the hand in both position and orientation.
                hand.grabOffset = hands[i].grip.Inverse() * grabbed->WorldPose();
                std::cout << "[XRGrab] " << kHandNames[i]
                          << " grabbed: " << hand.grab.Target() << std::endl;
                Pulse(i, 0.9f, 0.08f);
            }
        }
        else if (grabEvent == XRGrabLogic::Event::Ended)
        {
            hand.grabValid = false;
            std::cout << "[XRGrab] " << kHandNames[i] << " released: "
                      << hand.grab.Target() << std::endl;
            Pulse(i, 0.3f, 0.05f);
        }
        if (hand.grab.Active() && hand.grabValid)
        {
            out.grabbed = hand.grab.Target();
            if (poseSink_)
                poseSink_(out.grabbed, hands[i].grip * hand.grabOffset);
        }

        const std::string &shown = out.grabbed.empty() ? out.selected
                                                       : out.grabbed;
        const auto selectedVisual = shown.empty()
            ? nullptr : scene_->VisualByName(shown);
        if (!selectedVisual && !out.selected.empty())
            hand.logic.Clear();
        Highlight(hand.hoverBox,
                  out.hovered == shown ? nullptr : hovered);
        Highlight(hand.selectBox, selectedVisual);
    }
    return results;
}

void XRInteractionManager::Reset()
{
    if (scene_ && scene_->IsInitialized())
    {
        for (auto &hand : hands_)
        {
            for (auto *visual : {&hand.hoverBox, &hand.selectBox})
            {
                if (*visual)
                    scene_->DestroyVisual(*visual);
            }
        }
        for (auto *material : {&hoverMaterial_, &selectMaterial_})
        {
            if (*material)
                scene_->DestroyMaterial(*material);
        }
    }
    hands_ = {};
    ray_.reset();
    hoverMaterial_.reset();
    selectMaterial_.reset();
    scene_.reset();
}
