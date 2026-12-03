#include "simulators/gazebo_harmonic/gui/GazeboVisualization.hh"

#include <algorithm>
#include <iostream>
#include <map>

#include <gz/rendering/Geometry.hh>
#include <gz/rendering/Material.hh>
#include <gz/rendering/Scene.hh>
#include <gz/rendering/Visual.hh>

namespace vr::gazebo
{
namespace
{
constexpr const char *kHandNames[2] = {"left", "right"};
const gz::math::Color kHandColors[2] = {
    {0.1f, 0.4f, 1.0f, 1.0f}, {1.0f, 0.3f, 0.1f, 1.0f}};

gz::rendering::MaterialPtr MakeMaterial(const gz::rendering::ScenePtr &scene,
                                        const std::string &name,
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

gz::rendering::VisualPtr MakeVisual(const gz::rendering::ScenePtr &scene,
                                    const std::string &name, bool sphere,
                                    const gz::math::Vector3d &scale,
                                    const gz::rendering::MaterialPtr &material,
                                    bool wireframe = false)
{
    auto visual = scene->CreateVisual(name);
    auto geometry = sphere ? scene->CreateSphere() : scene->CreateBox();
    if (!visual || !geometry)
        return nullptr;
    visual->AddGeometry(geometry);
    visual->SetLocalScale(scale);
    visual->SetMaterial(material);
    visual->SetWireframe(wireframe);
    visual->SetVisible(false);
    scene->RootVisual()->AddChild(visual);
    return visual;
}

void Position(const gz::math::Pose3d &pose, std::ostream &out)
{
    out << '(' << pose.Pos().X() << ',' << pose.Pos().Y() << ','
        << pose.Pos().Z() << ')';
}
}

gz::math::Color GazeboVisualization::NamedColor(const std::string &name)
{
    static const std::map<std::string, gz::math::Color> colors{
        {"green", {0.1f, 1.0f, 0.3f, 1.0f}}, {"yellow", {1.0f, 0.9f, 0.1f, 1.0f}},
        {"cyan", {0.1f, 0.9f, 1.0f, 1.0f}},  {"blue", {0.2f, 0.4f, 1.0f, 1.0f}},
        {"red", {1.0f, 0.2f, 0.2f, 1.0f}},   {"white", {1.0f, 1.0f, 1.0f, 1.0f}}};
    const auto found = colors.find(name);
    return found == colors.end() ? colors.at("green") : found->second;
}

bool GazeboVisualization::Create(const gz::rendering::ScenePtr &scene)
{
    for (unsigned int i = 0; i < 2; ++i)
    {
        const std::string prefix = std::string("xr_controller_") + kHandNames[i];
        auto &hand = hands_[i];
        hand.bodyMaterial = MakeMaterial(scene, prefix + "_body", kHandColors[i]);
        hand.rayMaterial =
            MakeMaterial(scene, prefix + "_ray", {0.7f, 0.9f, 1.0f, 1.0f});
        hand.pressedMaterial =
            MakeMaterial(scene, prefix + "_ray_pressed", {1.0f, 0.9f, 0.1f, 1.0f});
        if (!hand.bodyMaterial || !hand.rayMaterial || !hand.pressedMaterial)
        {
            std::cerr << "[XRController] Material creation failed" << std::endl;
            return false;
        }
        const double ray = core::VisualizationState::kRayLength;
        hand.body = MakeVisual(scene, prefix + "_body", false,
                               {0.12, 0.04, 0.06}, hand.bodyMaterial);
        hand.ray = MakeVisual(scene, prefix + "_ray", false, {ray, 0.004, 0.004},
                              hand.rayMaterial);
        hand.tip = MakeVisual(scene, prefix + "_tip", true, {0.02, 0.02, 0.02},
                              hand.pressedMaterial);
        if (!hand.body || !hand.ray || !hand.tip)
        {
            std::cerr << "[XRController] Visual creation failed" << std::endl;
            return false;
        }
    }

    hoverMaterial_ =
        MakeMaterial(scene, "xr_highlight_hover", {1.0f, 0.9f, 0.1f, 1.0f});
    selectMaterial_ = MakeMaterial(scene, "xr_highlight_select", selectionColor_);
    grabMaterial_ =
        MakeMaterial(scene, "xr_highlight_grab", {0.1f, 0.9f, 1.0f, 1.0f});
    if (!hoverMaterial_ || !selectMaterial_ || !grabMaterial_)
    {
        std::cerr << "[XRSelect] Highlight material creation failed" << std::endl;
        return false;
    }
    const gz::math::Vector3d unit(1, 1, 1);
    selectBox_ = MakeVisual(scene, "xr_select_selected", false, unit,
                            selectMaterial_, true);
    grabBox_ =
        MakeVisual(scene, "xr_select_grabbed", false, unit, grabMaterial_, true);
    for (unsigned int i = 0; i < 2; ++i)
        hands_[i].hoverBox = MakeVisual(
            scene, std::string("xr_select_") + kHandNames[i] + "_hover", false,
            unit, hoverMaterial_, true);
    if (!selectBox_ || !grabBox_ || !hands_[0].hoverBox || !hands_[1].hoverBox)
    {
        std::cerr << "[XRSelect] Highlight creation failed" << std::endl;
        return false;
    }
    scene_ = scene;
    created_ = true;
    std::cout << "[XRController] Virtual controllers created (left blue, "
                 "right orange, ray "
              << core::VisualizationState::kRayLength << " m)" << std::endl;
    return true;
}

void GazeboVisualization::HideControllers()
{
    for (auto &hand : hands_)
        for (auto *visual : {&hand.body, &hand.ray, &hand.tip})
            if (*visual)
                (*visual)->SetVisible(false);
}

void GazeboVisualization::Highlight(const gz::rendering::VisualPtr &box,
                                    const std::string &target) const
{
    const auto visual = target.empty() ? nullptr : scene_->VisualByName(target);
    if (!visual)
    {
        box->SetVisible(false);
        return;
    }
    const auto bounds = visual->BoundingBox();
    const auto size = bounds.Size();
    box->SetWorldPose(
        gz::math::Pose3d(bounds.Center(), gz::math::Quaterniond::Identity));
    // A small margin keeps the wireframe from z-fighting with the object.
    constexpr double kMargin = 0.04;
    box->SetLocalScale(std::max(size.X(), 0.01) + kMargin,
                       std::max(size.Y(), 0.01) + kMargin,
                       std::max(size.Z(), 0.01) + kMargin);
    box->SetVisible(true);
}

void GazeboVisualization::Update(const gz::rendering::ScenePtr &scene,
                                 const core::VisualizationState &state)
{
    if (!scene || !scene->IsInitialized() || !scene->RootVisual())
        return;
    if (scene_ != scene)
    {
        Reset();
        if (!Create(scene))
        {
            Reset();
            return;
        }
    }

    for (unsigned int i = 0; i < 2; ++i)
    {
        auto &hand = hands_[i];
        const auto &h = state.hands[i];

        hand.body->SetVisible(h.gripVisible);
        if (h.gripVisible)
            hand.body->SetWorldPose(h.grip * gz::math::Pose3d(0.03, 0, 0, 0, 0, 0));

        hand.ray->SetVisible(h.aimVisible);
        hand.tip->SetVisible(h.aimVisible);
        if (h.aimVisible)
        {
            const double length = state.rayLengths[i];
            hand.ray->SetLocalScale(length, 0.004, 0.004);
            hand.ray->SetWorldPose(
                h.aim * gz::math::Pose3d(length / 2.0, 0, 0, 0, 0, 0));
            hand.tip->SetWorldPose(h.aim * gz::math::Pose3d(length, 0, 0, 0, 0, 0));
        }

        const bool pressed = h.trigger >= kTriggerPressed;
        if (pressed != hand.pressed)
        {
            hand.pressed = pressed;
            hand.ray->SetMaterial(pressed ? hand.pressedMaterial
                                          : hand.rayMaterial);
        }

        const bool tracked = h.gripVisible || h.aimVisible;
        if (tracked != hand.wasTracked)
        {
            hand.wasTracked = tracked;
            std::cout << "[XRController] " << kHandNames[i]
                      << (tracked ? " controller tracked"
                                  : " controller lost; hidden")
                      << std::endl;
        }
        Highlight(hand.hoverBox, state.hover[i]);
    }
    Highlight(selectBox_, state.selected);
    Highlight(grabBox_, state.grabbed);
    LogState(state);
}

void GazeboVisualization::LogState(const core::VisualizationState &state)
{
    const auto now = std::chrono::steady_clock::now();
    if (lastLog_.time_since_epoch().count() != 0 &&
        now - lastLog_ < std::chrono::seconds(1))
        return;
    lastLog_ = now;
    for (unsigned int i = 0; i < 2; ++i)
    {
        const auto &h = state.hands[i];
        std::cout << "[XRController] " << kHandNames[i]
                  << " gripVisible=" << h.gripVisible;
        if (h.gripVisible)
        {
            std::cout << " gripWorld=";
            Position(h.grip, std::cout);
        }
        std::cout << " aimVisible=" << h.aimVisible;
        if (h.aimVisible)
        {
            std::cout << " aimWorld=";
            Position(h.aim, std::cout);
        }
        std::cout << " trigger=" << h.trigger << " mode=" << state.mode
                  << std::endl;
    }
}

void GazeboVisualization::Reset()
{
    if (scene_ && scene_->IsInitialized())
    {
        for (auto &hand : hands_)
        {
            for (auto *visual : {&hand.body, &hand.ray, &hand.tip, &hand.hoverBox})
                if (*visual)
                    scene_->DestroyVisual(*visual);
            for (auto *material :
                 {&hand.bodyMaterial, &hand.rayMaterial, &hand.pressedMaterial})
                if (*material)
                    scene_->DestroyMaterial(*material);
        }
        for (auto *visual : {&selectBox_, &grabBox_})
            if (*visual)
                scene_->DestroyVisual(*visual);
        for (auto *material : {&hoverMaterial_, &selectMaterial_, &grabMaterial_})
            if (*material)
                scene_->DestroyMaterial(*material);
    }
    hands_ = {};
    selectBox_.reset();
    grabBox_.reset();
    hoverMaterial_.reset();
    selectMaterial_.reset();
    grabMaterial_.reset();
    scene_.reset();
    created_ = false;
    lastLog_ = {};
}
}
