#pragma once

#include <cstdint>

namespace vr::core
{
// Frame timing for the regression baseline (appHz, Begin total, Camera CPU)
// and for the dashboard. Times are seconds from SimulationClock.
class FrameCoordinator
{
public:
    struct Stats
    {
        double fps = 0.0;          // VR loop rate over the last 120 frames
        double frameTimeMs = 0.0;  // begin of frame -> submit, last frame
        double budgetMs = 0.0;     // 1000 / display refresh rate
    };
    struct EndInfo
    {
        bool shouldRender = false;
        int64_t predictedDisplayPeriodNs = 0;
        int64_t predictedDisplayTime = 0;
        uint32_t layers = 0;
    };

    static constexpr uint64_t kWindow = 120;

    void BeginFrame(double now);
    void RenderStarted(double now) { renderStart_ = now; }
    void RenderFinished(double now) { renderMs_ = (now - renderStart_) * 1e3; }
    // Call right before the frame is submitted.
    void Submitting(double now) { beginMs_ = (now - frameStart_) * 1e3; }
    // Call after a successful submission; logs every kWindow frames.
    void EndFrame(double now, const EndInfo &info);

    Stats GetStats() const { return {appHz_, beginMs_, budgetMs_}; }
    uint64_t FrameCount() const { return frames_; }
    void Reset() { *this = FrameCoordinator(); }

private:
    uint64_t frames_ = 0;
    double windowStart_ = -1.0;
    double frameStart_ = 0.0;
    double renderStart_ = 0.0;
    double renderMs_ = 0.0;
    double beginMs_ = 0.0;
    double appHz_ = 0.0;
    double budgetMs_ = 0.0;
};
}
