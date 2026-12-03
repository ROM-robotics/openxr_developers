#include <cmath>
#include <iostream>

#include "core/interaction/InteractionState.hh"
#include "core/grasping/ObjectGrab.hh"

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

int main()
{
    using gz::math::Pose3d;
    using gz::math::Vector3d;

    // The object keeps its pose relative to the hand, rotation included, so
    // grabbing never makes it jump.
    vr::core::ObjectGrab grab;
    const Pose3d hand(1, 2, 1.5, 0, 0, 0.5);
    const Pose3d object(1.5, 2.5, 1.5, 0.1, 0.2, 0.3);
    REQUIRE(grab.Begin(0, "box", hand, object));
    const auto same = grab.Target(0, hand);
    REQUIRE(same && (same->Pos() - object.Pos()).Length() < 1e-9);
    REQUIRE(same->Rot().Equal(object.Rot(), 1e-9));

    // Turning the hand 90 degrees about Z swings the object around it.
    const Pose3d turned(hand.Pos(), gz::math::Quaterniond(0, 0, 0.5 + M_PI / 2));
    const auto swung = grab.Target(0, turned);
    const Vector3d relative = object.Pos() - hand.Pos();
    const Vector3d expected =
        hand.Pos() + gz::math::Quaterniond(0, 0, M_PI / 2).RotateVector(relative);
    REQUIRE(swung && (swung->Pos() - expected).Length() < 1e-9);

    // One hand per model, one model per hand.
    REQUIRE(grab.HolderOf("box") == 0 && grab.HolderOf("ball") == -1);
    REQUIRE(!grab.Begin(1, "box", hand, object));
    REQUIRE(!grab.Begin(0, "ball", hand, object));
    REQUIRE(grab.Begin(1, "ball", hand, object));
    REQUIRE(!grab.Moved(0, hand));
    REQUIRE(grab.Moved(0, Pose3d(1.1, 2, 1.5, 0, 0, 0.5)));
    REQUIRE(!grab.Moved(0, Pose3d(1.005, 2, 1.5, 0, 0, 0.5)));
    grab.End(0);
    REQUIRE(!grab.Holding(0) && !grab.Target(0, hand));
    REQUIRE(grab.Begin(0, "box", hand, object));
    grab.Clear();
    REQUIRE(!grab.Holding(0) && !grab.Holding(1));

    // States follow the facts; Releasing lasts a moment before settling.
    using State = vr::core::InteractionState::State;
    vr::core::InteractionState state;
    vr::core::InteractionState::Facts facts;
    REQUIRE(!state.Update(facts, 0.01) && state.Get() == State::Idle);
    facts.hovering = true;
    REQUIRE(state.Update(facts, 0.01) && state.Get() == State::Hovering);
    facts.selected = true;
    state.Update(facts, 0.01);
    REQUIRE(state.Get() == State::Selected);
    facts.grabbed = true;
    state.Update(facts, 0.01);
    REQUIRE(state.Get() == State::Grabbed);
    facts.moved = true;
    state.Update(facts, 0.01);
    REQUIRE(state.Get() == State::Manipulating);
    facts.grabbed = facts.moved = false;
    state.Update(facts, 0.05);
    REQUIRE(state.Get() == State::Releasing);
    state.Update(facts, 0.05);
    REQUIRE(state.Get() == State::Releasing);
    state.Update(facts, 0.04);
    REQUIRE(state.Get() == State::Releasing);
    state.Update(facts, 0.02);
    REQUIRE(state.Get() == State::Selected);
    facts.selected = facts.hovering = false;
    state.Update(facts, 0.01);
    REQUIRE(state.Get() == State::Idle);

    std::cout << "vr::core::ObjectGrab test passed" << std::endl;
    return 0;
}
