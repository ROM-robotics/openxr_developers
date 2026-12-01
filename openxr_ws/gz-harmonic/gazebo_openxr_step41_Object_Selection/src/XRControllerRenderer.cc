#include "XRControllerRenderer.hh"

#include <iostream>
#include <string>

#include <gz/math/Color.hh>
#include <gz/rendering/Geometry.hh>
#include <gz/rendering/Material.hh>
#include <gz/rendering/Scene.hh>
#include <gz/rendering/Visual.hh>

namespace
{
constexpr const char *kHandNames[2] = {"left", "right"};
const gz::math::Color kHandColors[2] = {
    {0.1f, 0.4f, 1.0f, 1.0f}, {1.0f, 0.3f, 0.1f, 1.0f}};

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

gz::rendering::VisualPtr MakeVisual(
    const gz::rendering::ScenePtr &scene, const std::string &name,
    bool sphere, const gz::math::Vector3d &scale,
    const gz::rendering::MaterialPtr &material)
{
    auto visual = scene->CreateVisual(name);
    auto geometry = sphere ? scene->CreateSphere() : scene->CreateBox();
    if (!visual || !geometry)
        return nullptr;
    visual->AddGeometry(geometry);
    visual->SetLocalScale(scale);
    visual->SetMaterial(material);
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

bool XRControllerRenderer::Create(const gz::rendering::ScenePtr &scene)
{
    for (unsigned int i = 0; i < 2; ++i)
    {
        const std::string prefix = std::string("xr_controller_") + kHandNames[i];
        auto &hand = hands_[i];
        hand.bodyMaterial = MakeMaterial(scene, prefix + "_body", kHandColors[i]);
        hand.rayMaterial = MakeMaterial(scene, prefix + "_ray",
                                        {0.7f, 0.9f, 1.0f, 1.0f});
        hand.pressedMaterial = MakeMaterial(scene, prefix + "_ray_pressed",
                                            {1.0f, 0.9f, 0.1f, 1.0f});
        if (!hand.bodyMaterial || !hand.rayMaterial || !hand.pressedMaterial)
        {
            std::cerr << "[XRController] Material creation failed" << std::endl;
            return false;
        }
        hand.body = MakeVisual(scene, prefix + "_body", false,
                               {0.12, 0.04, 0.06}, hand.bodyMaterial);
        hand.ray = MakeVisual(scene, prefix + "_ray", false,
                              {kRayLength, 0.004, 0.004}, hand.rayMaterial);
        hand.tip = MakeVisual(scene, prefix + "_tip", true,
                              {0.02, 0.02, 0.02}, hand.pressedMaterial);
        if (!hand.body || !hand.ray || !hand.tip)
        {
            std::cerr << "[XRController] Visual creation failed" << std::endl;
            return false;
        }
    }
    scene_ = scene;
    created_ = true;
    std::cout << "[XRController] Virtual controllers created (left blue, "
                 "right orange, ray " << kRayLength << " m)" << std::endl;
    return true;
}

void XRControllerRenderer::HideAll()
{
    for (auto &hand : hands_)
    {
        for (auto *visual : {&hand.body, &hand.ray, &hand.tip})
        {
            if (*visual)
                (*visual)->SetVisible(false);
        }
    }
}

void XRControllerRenderer::Update(
    const gz::rendering::ScenePtr &scene,
    const std::array<XRControllerMapper::HandWorld, 2> &hands,
    const std::array<double, 2> &rayLengths)
{
    if (!scene || !scene->IsInitialized() || !scene->RootVisual())
        return;
    if (scene_ != scene)
    {
        Reset();
        scene_ = scene;
        if (!Create(scene))
        {
            Reset();
            return;
        }
    }

    for (unsigned int i = 0; i < 2; ++i)
    {
        auto &hand = hands_[i];
        const auto &state = hands[i];

        hand.body->SetVisible(state.gripVisible);
        if (state.gripVisible)
            hand.body->SetWorldPose(
                state.grip * gz::math::Pose3d(0.03, 0, 0, 0, 0, 0));

        hand.ray->SetVisible(state.aimVisible);
        hand.tip->SetVisible(state.aimVisible);
        if (state.aimVisible)
        {
            const double length = rayLengths[i];
            hand.ray->SetLocalScale(length, 0.004, 0.004);
            hand.ray->SetWorldPose(
                state.aim * gz::math::Pose3d(length / 2.0, 0, 0, 0, 0, 0));
            hand.tip->SetWorldPose(
                state.aim * gz::math::Pose3d(length, 0, 0, 0, 0, 0));
        }

        const bool pressed = state.trigger >= kTriggerPressed;
        if (pressed != hand.pressed)
        {
            hand.pressed = pressed;
            hand.ray->SetMaterial(pressed ? hand.pressedMaterial
                                          : hand.rayMaterial);
        }

        const bool tracked = state.gripVisible || state.aimVisible;
        if (tracked != hand.wasTracked)
        {
            hand.wasTracked = tracked;
            std::cout << "[XRController] " << kHandNames[i]
                      << (tracked ? " controller tracked"
                                  : " controller lost; hidden")
                      << std::endl;
        }
    }
    LogState(hands);
}

void XRControllerRenderer::LogState(
    const std::array<XRControllerMapper::HandWorld, 2> &hands)
{
    const auto now = std::chrono::steady_clock::now();
    if (lastLog_.time_since_epoch().count() != 0 &&
        now - lastLog_ < std::chrono::seconds(1))
        return;
    lastLog_ = now;
    for (unsigned int i = 0; i < 2; ++i)
    {
        const auto &h = hands[i];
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
        std::cout << " trigger=" << h.trigger << std::endl;
    }
}

void XRControllerRenderer::Reset()
{
    if (scene_ && scene_->IsInitialized())
    {
        for (auto &hand : hands_)
        {
            for (auto *visual : {&hand.body, &hand.ray, &hand.tip})
            {
                if (*visual)
                    scene_->DestroyVisual(*visual);
            }
            for (auto *material : {&hand.bodyMaterial, &hand.rayMaterial, &hand.pressedMaterial})
            {
                if (*material)
                    scene_->DestroyMaterial(*material);
            }
        }
    }
    hands_ = {};
    scene_.reset();
    created_ = false;
    lastLog_ = {};
}
