#include <cmath>
#include <iostream>

#include "core/locomotion/Locomotion.hh"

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

namespace
{
bool Near(const gz::math::Vector3d &a, const gz::math::Vector3d &b)
{
    return (a - b).Length() < 1e-6;
}
}

int main()
{
    using gz::math::Pose3d;
    using gz::math::Vector3d;
    const Pose3d anchor(0, 0, 2.0, 0, 0, 0);
    const Vector3d head(0, 0, 2.0);

    // The deadzone ignores drift and ramps up smoothly from its edge.
    REQUIRE(vr::core::Locomotion::Deadzone(0.1, 0.15) == 0.0);
    REQUIRE(std::abs(vr::core::Locomotion::Deadzone(1.0, 0.15) - 1.0) < 1e-9);
    REQUIRE(std::abs(vr::core::Locomotion::Deadzone(-0.575, 0.15) + 0.5) < 1e-9);

    // No input leaves the anchor untouched.
    auto moved = vr::core::Locomotion::Step(anchor, head, 0.0, 0.05, -0.1, 0.05, 0.05);
    REQUIRE(Near(moved.Pos(), anchor.Pos()));

    // Full forward for 0.05 s at 2 m/s moves 0.1 m along the heading (+X).
    moved = vr::core::Locomotion::Step(anchor, head, 0.0, 0.0, 1.0, 0.0, 0.05);
    REQUIRE(Near(moved.Pos(), {0.1, 0.0, 2.0}));

    // Facing +Y (yaw 90 degrees): forward is +Y and the stick's right is +X.
    const double yaw = M_PI / 2.0;
    moved = vr::core::Locomotion::Step(anchor, head, yaw, 0.0, 1.0, 0.0, 0.05);
    REQUIRE(Near(moved.Pos(), {0.0, 0.1, 2.0}));
    moved = vr::core::Locomotion::Step(anchor, head, yaw, 1.0, 0.0, 0.0, 0.05);
    REQUIRE(Near(moved.Pos(), {0.1, 0.0, 2.0}));

    // Long frame gaps are clamped so a stall never teleports the rig.
    moved = vr::core::Locomotion::Step(anchor, head, 0.0, 0.0, 1.0, 0.0, 5.0);
    REQUIRE(Near(moved.Pos(), {0.2, 0.0, 2.0}));

    // Turning right rotates the rig clockwise about the head, which does not
    // move: a tracked point at the head still maps to the same world spot.
    const Pose3d offset(0.5, -0.3, 0.0, 0, 0, 0);
    const Vector3d headWorld = (anchor * offset).Pos();
    moved = vr::core::Locomotion::Step(anchor, headWorld, 0.0, 0.0, 0.0, 1.0, 0.1);
    REQUIRE(Near((moved * offset).Pos(), headWorld));
    REQUIRE(moved.Rot().Yaw() < 0.0);
    REQUIRE(std::abs(moved.Rot().Yaw() + 0.1 * vr::core::Locomotion::Config{}.turnRate) < 1e-9);

    std::cout << "XRLocomotion tests passed\n";
    return 0;
}
