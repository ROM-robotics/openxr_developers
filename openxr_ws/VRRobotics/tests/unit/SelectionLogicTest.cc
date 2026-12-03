#include <iostream>

#include "core/interaction/SelectionLogic.hh"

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
    vr::core::SelectionLogic logic;

    // Hovering without pressing never selects.
    REQUIRE(!logic.Update("box", 0.0f));
    REQUIRE(logic.Selected().empty());

    // A press on a hovered object selects it, and holding does not repeat.
    REQUIRE(logic.Update("box", 1.0f));
    REQUIRE(logic.Selected() == "box");
    REQUIRE(!logic.Update("box", 1.0f));

    // Trigger noise between the thresholds is not a new press.
    REQUIRE(!logic.Update("box", 0.45f));
    REQUIRE(!logic.Update("box", 0.7f));
    REQUIRE(logic.Selected() == "box");

    // Release, then pressing another object switches the selection.
    REQUIRE(!logic.Update("box", 0.0f));
    REQUIRE(logic.Update("actor", 1.0f));
    REQUIRE(logic.Selected() == "actor");

    // Pressing the selected object again deselects it.
    REQUIRE(!logic.Update("actor", 0.0f));
    REQUIRE(logic.Update("actor", 1.0f));
    REQUIRE(logic.Selected().empty());

    // Pressing on empty space clears a selection.
    REQUIRE(!logic.Update("box", 0.0f));
    REQUIRE(logic.Update("box", 1.0f));
    REQUIRE(!logic.Update("box", 0.0f));
    REQUIRE(logic.Update("", 1.0f));
    REQUIRE(logic.Selected().empty());

    std::cout << "vr::core::SelectionLogic tests passed\n";
    return 0;
}
