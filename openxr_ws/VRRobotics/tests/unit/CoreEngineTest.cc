#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>

#include "core/CoreEngine.hh"
#include "tests/mock/MockSimulatorDriver.hh"

#define REQUIRE(condition)                                                    \
    do                                                                        \
    {                                                                         \
        if (!(condition))                                                     \
        {                                                                     \
            std::cerr << "Failed at line " << __LINE__ << ": " #condition     \
                      << '\n';                                                \
            return 1;                                                         \
        }                                                                     \
    } while (false)

using namespace vr::core;
using L = LogicalInput;

namespace
{
struct Rig
{
    CoreEngine core;
    vr::test::MockSimulatorDriver sim;
    double now = 100.0;
    std::vector<HapticRequest> haptics;

    // Both controllers at the same tracking pose. Eyes at the tracking origin,
    // so tracking space lands on the world anchor (0, 0, 2).
    CoreFrameResult Frame(const gz::math::Pose3d &aim, float selectRight = 0,
                          float gripRight = 0, float gripLeft = 0,
                          InputFrame input = {})
    {
        for (auto &hand : input.hands)
        {
            hand.gripValid = hand.aimValid = true;
            hand.grip = hand.aim = aim;
        }
        input.Set(L::TriggerRight, selectRight);
        input.Set(L::GripRight, gripRight);
        input.Set(L::GripLeft, gripLeft);
        const std::array<EyeView, 2> eyes{};
        auto result = core.Update(sim, input, eyes, now);
        now += 0.011;
        haptics.insert(haptics.end(), result.haptics.begin(),
                       result.haptics.end());
        return result;
    }
    bool Pulsed(float amplitude) const
    {
        return std::any_of(haptics.begin(), haptics.end(),
                           [&](const HapticRequest &h)
                           { return std::abs(h.amplitude - amplitude) < 1e-6f; });
    }
};

const gz::math::Pose3d kForward(0, 0, 0, 0, 0, 0);
const gz::math::Pose3d kLeft(0, 0, 0, 0, 0, 1.5707963);
const gz::math::Pose3d kSide(0, 0, 0, 0, 0, -1.5707963);
const gz::math::Pose3d kMoved(0, 1.0, 0, 0, 0, 0);
}

int main()
{
    Rig rig;
    rig.sim.objects["target_box"] = {gz::math::Pose3d(3, 0, 2, 0, 0, 0)};
    rig.sim.objects["other_box"] = {gz::math::Pose3d(0, -3, 2, 0, 0, 0)};
    auto &sim = rig.sim;
    auto &core = rig.core;

    // Hover: the right ray stops 2.5 m ahead at the sphere surface.
    auto r = rig.Frame(kForward);
    REQUIRE(r.trackingToWorld && r.trackingToWorld->Pos() == gz::math::Vector3d(0, 0, 2));
    REQUIRE(r.visuals.hover[1] == "target_box");
    REQUIRE(std::abs(r.visuals.rayLengths[1] - 2.5) < 1e-6);
    REQUIRE(core.Interaction().Selected().empty());
    REQUIRE(r.visuals.mode == "NAVIGATE");

    // Empty space: no hover, default ray length.
    r = rig.Frame(kLeft);
    REQUIRE(r.visuals.hover[1].empty());
    REQUIRE(r.visuals.rayLengths[1] == VisualizationState::kRayLength);

    // Select with the right trigger; the selection survives aiming away.
    r = rig.Frame(kForward, 1.0f);
    REQUIRE(core.Interaction().Selected() == "target_box");
    REQUIRE(r.visuals.selected == "target_box" && r.visuals.hover[1].empty());
    r = rig.Frame(kLeft);
    REQUIRE(core.Interaction().Selected() == "target_box");
    // Pressing on empty space clears it.
    r = rig.Frame(kLeft, 1.0f);
    REQUIRE(core.Interaction().Selected().empty());
    r = rig.Frame(kLeft);

    // Gripping a hovered but unselected object grabs nothing.
    r = rig.Frame(kForward, 0, 1.0f);
    REQUIRE(r.visuals.grabbed.empty() && sim.holds.empty());
    REQUIRE(core.Interaction().State() == InteractionState::State::Hovering);
    r = rig.Frame(kForward);

    // Select, then grip: held at its own pose, highlight turns to "grabbed".
    r = rig.Frame(kForward, 1.0f);
    r = rig.Frame(kForward);
    REQUIRE(core.Interaction().State() == InteractionState::State::Selected);
    r = rig.Frame(kForward, 0, 1.0f);
    REQUIRE(r.visuals.grabbed == "target_box" && r.visuals.selected.empty());
    REQUIRE(core.Interaction().State() == InteractionState::State::Grabbed);
    REQUIRE(sim.holds.size() == 1 &&
            sim.holds.back().second.Pos() == gz::math::Vector3d(3, 0, 2));

    // Moving the hand 1 m to +Y moves the object with it; the trigger over
    // empty space does not change the selection of a held object.
    r = rig.Frame(kMoved, 1.0f, 1.0f);
    REQUIRE(r.visuals.grabbed == "target_box");
    REQUIRE(core.Interaction().Selected() == "target_box");
    REQUIRE((sim.holds.back().second.Pos() - gz::math::Vector3d(3, 1, 2)).Length() < 1e-9);
    REQUIRE(core.Interaction().State() == InteractionState::State::Manipulating);

    // The left hand cannot take it while the right hand holds it.
    r = rig.Frame(kMoved, 0, 1.0f, 1.0f);
    REQUIRE(core.Grasping().Holding(1) && !core.Grasping().Holding(0));
    REQUIRE(sim.releases.empty());

    // Release (tracked) sends an explicit release; the left grip was already
    // down, so it still grabs nothing.
    const auto holdsBefore = sim.holds.size();
    r = rig.Frame(kMoved, 0, 0, 1.0f);
    REQUIRE(sim.releases.size() == 1 && sim.releases.back() == "target_box");
    REQUIRE(!core.Grasping().HoldingAny() && sim.holds.size() == holdsBefore);
    REQUIRE(core.Interaction().State() == InteractionState::State::Releasing);
    r = rig.Frame(kMoved);
    rig.now += 0.25;
    r = rig.Frame(kMoved);
    REQUIRE(core.Interaction().State() == InteractionState::State::Selected);

    // The left hand can grab it once it is free.
    r = rig.Frame(kForward, 0, 0, 1.0f);
    REQUIRE(core.Grasping().Holding(0));
    r = rig.Frame(kForward);
    REQUIRE(sim.releases.size() == 2);

    // Losing tracking while holding drops it without a release message.
    r = rig.Frame(kForward, 0, 1.0f);
    REQUIRE(core.Grasping().Holding(1));
    const auto sentBefore = sim.holds.size();
    r = core.HideControllers(sim, rig.now);
    REQUIRE(!core.Grasping().HoldingAny() && sim.holds.size() == sentBefore);
    REQUIRE(sim.releases.size() == 2);
    REQUIRE(!r.visuals.hands[0].gripVisible && !r.visuals.hands[1].aimVisible);
    REQUIRE(r.visuals.selected == "target_box");  // selection stays visible
    r = rig.Frame(kForward);

    // A non-interactive object blocks the ray but is not hovered.
    sim.objects["other_box"].interactive = false;
    r = rig.Frame(kSide);
    REQUIRE(r.visuals.hover[1].empty());
    REQUIRE(std::abs(r.visuals.rayLengths[1] - 2.5) < 1e-6);
    r = rig.Frame(kSide, 1.0f);
    REQUIRE(core.Interaction().Selected() != "other_box");
    r = rig.Frame(kSide);
    sim.objects["other_box"].interactive = true;
    r = rig.Frame(kSide);
    REQUIRE(r.visuals.hover[1] == "other_box");

    // The ray reaches only as far as the configured distance.
    core.Interaction().SetMaxRayDistance(2.0);
    r = rig.Frame(kForward);
    REQUIRE(r.visuals.hover[1].empty() &&
            r.visuals.rayLengths[1] == VisualizationState::kRayLength);
    core.Interaction().SetMaxRayDistance(10.0);

    // Cues: hover (0.15), select (0.5), grab (0.9) and release (0.3).
    REQUIRE(rig.Pulsed(0.15f) && rig.Pulsed(0.5f) && rig.Pulsed(0.9f) &&
            rig.Pulsed(0.3f));

    // Buttons: A pause, Y reset, X dashboard, each with a 0.5 pulse.
    {
        rig.haptics.clear();
        InputFrame in;
        in.Set(L::PrimaryRight, 1.0f);
        rig.Frame(kLeft, 0, 0, 0, in);
        rig.Frame(kLeft, 0, 0, 0, in);  // held: no second press
        REQUIRE(sim.pauses == 1);
        REQUIRE(rig.haptics.size() == 1 && rig.haptics[0].hand == 1 &&
                rig.haptics[0].amplitude == 0.5f);
        in = {};
        in.Set(L::SecondaryLeft, 1.0f);
        rig.Frame(kLeft, 0, 0, 0, in);
        REQUIRE(sim.resets == 1);
        in = {};
        in.Set(L::PrimaryLeft, 1.0f);
        r = rig.Frame(kLeft, 0, 0, 0, in);
        REQUIRE(r.visuals.dashboard == DashboardMode::Hud);
        rig.Frame(kLeft);
    }

    // Locomotion: full forward stick for 0.1 s walks 0.2 m at 2 m/s, and
    // the left trigger (sprint) makes it 2.5x faster.
    {
        InputFrame in;
        in.stick[0] = {0.0f, 1.0f};
        rig.Frame(kLeft, 0, 0, 0, in);
        const auto before = core.Anchor().Pose().Pos();
        rig.now += 0.1 - 0.011;
        rig.Frame(kLeft, 0, 0, 0, in);
        const double walked = core.Anchor().Pose().Pos().X() - before.X();
        rig.now += 0.1 - 0.011;
        in.Set(L::TriggerLeft, 1.0f);
        const auto mid = core.Anchor().Pose().Pos();
        rig.Frame(kLeft, 0, 0, 0, in);
        const double sprinted = core.Anchor().Pose().Pos().X() - mid.X();
        REQUIRE(std::abs(walked - 0.2) < 1e-6);
        REQUIRE(std::abs(sprinted - 0.5) < 1e-6);
        rig.Frame(kLeft);
    }

    // Interaction modes: a second mode reachable with the right stick click,
    // where the right trigger grabs instead of selecting.
    {
        auto bindings = BindingSet::Default();
        bindings.global.push_back({L::StickClickRight, Action::CycleMode});
        bindings.modes[InteractionMode::Grab] = {
            {L::TriggerRight, Action::Grab}};
        core.Controller().SetBindings(bindings);
        REQUIRE(core.ModeName() == "NAVIGATE");
        rig.haptics.clear();
        InputFrame in;
        in.Set(L::StickClickRight, 1.0f);
        r = rig.Frame(kLeft, 0, 0, 0, in);
        REQUIRE(core.ModeName() == "GRAB" && r.visuals.mode == "GRAB");
        REQUIRE(rig.haptics.size() == 1);
        REQUIRE(core.Controller().HandValue(Action::Select, 1) == 0.0f);
        r = rig.Frame(kLeft, 1.0f);
        REQUIRE(core.Controller().HandValue(Action::Grab, 1) == 1.0f);
        r = rig.Frame(kLeft);
        // Hot reload keeps the mode while it still exists.
        core.Controller().SetBindings(bindings);
        REQUIRE(core.ModeName() == "GRAB");
        core.Controller().SetBindings(BindingSet::Default());
        REQUIRE(core.ModeName() == "NAVIGATE");
    }

    // Recenter (B) re-aligns to the current head: a head 1 m to the side
    // becomes the new origin.
    {
        InputFrame in;
        in.Set(L::SecondaryRight, 1.0f);
        std::array<EyeView, 2> eyes{};
        eyes[0].pose = eyes[1].pose = gz::math::Pose3d(0, 1, 0, 0, 0, 0);
        const auto anchor = core.Anchor().Pose();
        auto res = core.Update(sim, in, eyes, rig.now);
        REQUIRE(res.trackingToWorld);
        REQUIRE((res.eyeWorld[0].Pos() - anchor.Pos()).Length() < 1e-9);
    }

    std::cout << "CoreEngine tests passed\n";
    return 0;
}
