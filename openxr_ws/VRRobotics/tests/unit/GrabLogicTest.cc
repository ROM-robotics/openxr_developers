#include <iostream>

#include "core/grasping/GrabLogic.hh"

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
    using Event = vr::core::GrabLogic::Event;
    vr::core::GrabLogic grab;

    // No target: pressing the grip grabs nothing.
    REQUIRE(grab.Update(1.0f, true, "") == Event::Idle && !grab.Active());
    REQUIRE(grab.Update(0.0f, true, "box") == Event::Idle);

    // A fresh press on a target begins the grab and locks that target.
    REQUIRE(grab.Update(1.0f, true, "box") == Event::Began);
    REQUIRE(grab.Active() && grab.Target() == "box");

    // Moving the ray off the object or easing the grip a little keeps it.
    REQUIRE(grab.Update(0.5f, true, "") == Event::Idle && grab.Active());
    REQUIRE(grab.Update(1.0f, true, "actor") == Event::Idle);
    REQUIRE(grab.Target() == "box");

    // Releasing the grip ends it.
    REQUIRE(grab.Update(0.0f, true, "box") == Event::Ended && !grab.Active());

    // Sliding onto an object with the grip already held must not grab.
    REQUIRE(grab.Update(1.0f, true, "") == Event::Idle);
    REQUIRE(grab.Update(1.0f, true, "box") == Event::Idle && !grab.Active());
    REQUIRE(grab.Update(0.0f, true, "box") == Event::Idle);
    REQUIRE(grab.Update(1.0f, true, "box") == Event::Began);

    // Losing the controller ends the grab, and the held grip needs a release
    // before the next grab.
    REQUIRE(grab.Update(1.0f, false, "box") == Event::Ended);
    REQUIRE(grab.Update(1.0f, true, "box") == Event::Idle);
    REQUIRE(grab.Update(0.0f, true, "box") == Event::Idle);
    REQUIRE(grab.Update(1.0f, true, "box") == Event::Began);

    // A grab that could not start is cancelled and needs a fresh press.
    grab.Cancel();
    REQUIRE(!grab.Active());
    REQUIRE(grab.Update(1.0f, true, "box") == Event::Idle);
    REQUIRE(grab.Update(0.0f, true, "box") == Event::Idle);
    REQUIRE(grab.Update(1.0f, true, "box") == Event::Began);

    std::cout << "vr::core::GrabLogic tests passed\n";
    return 0;
}
