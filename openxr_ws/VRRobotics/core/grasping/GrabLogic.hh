#pragma once

#include <string>

// Grip-button grab state for one hand. A grab begins on a grip press edge
// while a target is available and ends when the grip is released or the
// controller is no longer tracked, so a lost controller never drags an object.
namespace vr::core
{
class GrabLogic
{
public:
    static constexpr float kPress = 0.7f;
    static constexpr float kRelease = 0.3f;

    enum class Event { Idle, Began, Ended };

    Event Update(float squeeze, bool tracked, const std::string &target)
    {
        if (active_)
        {
            if (!tracked || squeeze <= kRelease)
            {
                active_ = false;
                armed_ = squeeze <= kRelease;
                return Event::Ended;
            }
            return Event::Idle;
        }
        if (squeeze <= kRelease)
            armed_ = true;
        // Only a fresh press grabs: sliding onto an object with the grip
        // already held must not pick it up, so a press without a target
        // consumes the press.
        if (squeeze >= kPress)
        {
            const bool grab = armed_ && tracked && !target.empty();
            armed_ = false;
            if (grab)
            {
                active_ = true;
                target_ = target;
                return Event::Began;
            }
        }
        return Event::Idle;
    }

    // Drops a grab that could not be started; the grip must be released and
    // pressed again before the next one.
    void Cancel()
    {
        active_ = false;
        armed_ = false;
    }

    bool Active() const { return active_; }
    const std::string &Target() const { return target_; }

private:
    bool active_ = false;
    bool armed_ = true;
    std::string target_;
};
}
