#pragma once

#include <vector>

#include "core/events/EventBus.hh"

namespace vr::core
{
struct HapticRequest
{
    unsigned int hand = 0;
    float amplitude = 0.0f;  // 0..1
    float seconds = 0.0f;
};

// Feedback policy: which event gives which vibration. The requests are
// collected during the frame and sent to the XR driver by the caller.
class HapticManager
{
public:
    struct Cue
    {
        float amplitude;
        float seconds;
    };
    struct Policy
    {
        Cue hover{0.15f, 0.03f};
        Cue select{0.5f, 0.05f};
        Cue deselect{0.25f, 0.05f};
        Cue grab{0.9f, 0.08f};
        Cue release{0.3f, 0.05f};
        Cue button{0.5f, 0.05f};
    };

    explicit HapticManager(EventBus &events);

    void SetEnabled(bool enabled) { enabled_ = enabled; }
    void SetPolicy(const Policy &policy) { policy_ = policy; }

    // Requests collected since the previous call.
    std::vector<HapticRequest> Take();

private:
    void OnEvent(const CoreEvent &event);
    void Add(unsigned int hand, const Cue &cue);

    Policy policy_;
    bool enabled_ = true;
    std::vector<HapticRequest> pending_;
};
}
