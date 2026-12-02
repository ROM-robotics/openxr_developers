#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>

#include "XRControls.hh"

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
bool Has(const std::vector<ButtonPress> &presses, Action action,
         unsigned int hand)
{
    for (const auto &press : presses)
        if (press.action == action && press.hand == hand)
            return true;
    return false;
}
}

int main()
{
    XRInput::HandState left, right, idle;

    // Defaults: A pauses, B recenters, X cycles the dashboard, Y resets.
    XRControls controls;
    right.primary = true;
    auto presses = controls.Update(idle, right);
    REQUIRE(presses.size() == 1 && Has(presses, Action::Pause, 1));
    // Holding does not repeat; releasing and pressing again does.
    REQUIRE(controls.Update(idle, right).empty());
    right.primary = false;
    REQUIRE(controls.Update(idle, right).empty());
    right.primary = true;
    REQUIRE(Has(controls.Update(idle, right), Action::Pause, 1));
    right.primary = false;
    controls.Update(idle, right);

    right.secondary = true;
    REQUIRE(Has(controls.Update(idle, right), Action::Recenter, 1));
    right.secondary = false;
    left.primary = true;
    REQUIRE(Has(controls.Update(left, right), Action::CycleDashboard, 0));
    left.primary = false;
    left.secondary = true;
    REQUIRE(Has(controls.Update(left, right), Action::ResetWorld, 0));
    left.secondary = false;
    controls.Update(left, right);

    // Select is the right trigger only; the left trigger is the sprint key.
    left.trigger = 1.0f;
    right.trigger = 0.0f;
    controls.Update(left, right);
    REQUIRE(controls.HandValue(Action::Select, 0) == 0.0f);
    REQUIRE(controls.Value(Action::Sprint) == 1.0f);
    REQUIRE(controls.Remap(left, 0).trigger == 0.0f);
    left.trigger = 0.0f;
    right.trigger = 0.8f;
    controls.Update(left, right);
    REQUIRE(controls.Remap(right, 1).trigger == 0.8f);
    REQUIRE(controls.Remap(left, 0).trigger == 0.0f);
    REQUIRE(controls.Value(Action::Sprint) == 0.0f);

    // Grab uses both grips, each on its own hand.
    right.trigger = 0.0f;
    left.squeeze = 0.9f;
    controls.Update(left, right);
    REQUIRE(controls.Remap(left, 0).squeeze == 0.9f);
    REQUIRE(controls.Remap(right, 1).squeeze == 0.0f);

    // Remapping: a file moves Pause to the left stick and unbinds Sprint,
    // while actions it does not mention keep their defaults.
    std::vector<std::string> errors;
    const auto bindings = XRControls::Parse(
        "# comment\n"
        "pause = LeftStick   # inline comment\n"
        "Sprint = None\n"
        "Grab = RightGrip, X\n",
        errors);
    REQUIRE(errors.empty());
    XRControls custom;
    custom.SetBindings(bindings);
    XRInput::HandState stick;
    stick.stickClick = true;
    REQUIRE(Has(custom.Update(stick, idle), Action::Pause, 0));
    stick.stickClick = false;
    custom.Update(stick, idle);
    right.primary = true;  // A no longer pauses
    REQUIRE(!Has(custom.Update(idle, right), Action::Pause, 1));
    left.trigger = 1.0f;
    custom.Update(left, idle);
    REQUIRE(custom.Value(Action::Sprint) == 0.0f);
    int recenter = 0, grab = 0;
    for (const auto &b : bindings)
    {
        recenter += b.action == Action::Recenter && b.button == Button::B;
        grab += b.action == Action::Grab;
    }
    REQUIRE(recenter == 1 && grab == 2);

    // Mistakes are reported and skipped, the good lines still apply.
    errors.clear();
    const auto partial = XRControls::Parse(
        "Fly = A\nPause = Banana\nRecenter = Y\nno equals sign\n", errors);
    REQUIRE(errors.size() == 3);
    bool recenterOnY = false, pauseOnA = false;
    for (const auto &b : partial)
    {
        recenterOnY |= b.action == Action::Recenter && b.button == Button::Y;
        pauseOnA |= b.action == Action::Pause && b.button == Button::A;
    }
    REQUIRE(recenterOnY && pauseOnA);

    // The shipped controls.conf is valid and spells out the default mapping.
    std::ifstream file(CONTROLS_CONF);
    REQUIRE(file.good());
    std::stringstream text;
    text << file.rdbuf();
    errors.clear();
    auto shipped = XRControls::Parse(text.str(), errors);
    auto defaults = XRControls::DefaultBindings();
    REQUIRE(errors.empty() && shipped.size() == defaults.size());
    const auto key = [](const Binding &b)
    { return static_cast<int>(b.action) * 100 + static_cast<int>(b.button); };
    const auto sorted = [&](std::vector<Binding> v)
    {
        std::sort(v.begin(), v.end(), [&](const Binding &a, const Binding &b)
                  { return key(a) < key(b); });
        return v;
    };
    shipped = sorted(shipped);
    defaults = sorted(defaults);
    for (size_t i = 0; i < shipped.size(); ++i)
        REQUIRE(key(shipped[i]) == key(defaults[i]));

    std::cout << "XRControls tests passed\n";
    return 0;
}
