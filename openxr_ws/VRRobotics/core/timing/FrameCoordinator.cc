#include "core/timing/FrameCoordinator.hh"

#include <iostream>

namespace vr::core
{
void FrameCoordinator::BeginFrame(double now)
{
    if (windowStart_ < 0.0)
        windowStart_ = now;
    frameStart_ = now;
    renderMs_ = 0.0;
}

void FrameCoordinator::EndFrame(double now, const EndInfo &info)
{
    ++frames_;
    if (frames_ % kWindow != 0)
        return;
    const double seconds = now - windowStart_;
    appHz_ = seconds > 0.0 ? static_cast<double>(kWindow) / seconds : 0.0;
    windowStart_ = now;
    const double targetHz = info.predictedDisplayPeriodNs > 0
        ? 1e9 / static_cast<double>(info.predictedDisplayPeriodNs) : 0.0;
    budgetMs_ = targetHz > 0.0 ? 1000.0 / targetHz : 0.0;
    std::cout << "[XRRuntime] Frame: " << frames_
              << " | shouldRender: " << info.shouldRender
              << " | appHz: " << appHz_
              << " | predictedHz: " << targetHz
              << " | Begin total ms: " << beginMs_
              << " | Camera CPU ms: " << renderMs_
              << " | predictedDisplayTime: " << info.predictedDisplayTime
              << " | Submitted layers: " << info.layers << std::endl;
}
}
