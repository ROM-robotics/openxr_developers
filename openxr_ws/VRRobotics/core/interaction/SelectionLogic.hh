#pragma once

#include <string>

// Trigger-driven selection state for one hand. Pressing the trigger while an
// object is hovered selects it (pressing again on it deselects); pressing on
// empty space clears the selection. Hysteresis avoids re-triggering on noise.
namespace vr::core
{
class SelectionLogic
{
public:
    static constexpr float kPress = 0.6f;
    static constexpr float kRelease = 0.3f;

    // Returns true when the selection changed on this update.
    bool Update(const std::string &hovered, float trigger)
    {
        bool changed = false;
        if (!pressed_ && trigger >= kPress)
        {
            pressed_ = true;
            const std::string next =
                (hovered.empty() || hovered == selected_) ? std::string()
                                                           : hovered;
            changed = next != selected_;
            selected_ = next;
        }
        else if (pressed_ && trigger <= kRelease)
        {
            pressed_ = false;
        }
        return changed;
    }

    void Clear() { selected_.clear(); pressed_ = false; }
    // Follows a selection made elsewhere (the other hand) without touching
    // the trigger state.
    void Set(const std::string &selected) { selected_ = selected; }
    const std::string &Selected() const { return selected_; }

private:
    bool pressed_ = false;
    std::string selected_;
};
}
