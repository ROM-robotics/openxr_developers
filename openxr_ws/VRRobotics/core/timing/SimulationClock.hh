#pragma once

#include <chrono>

namespace vr::core
{
// Monotonic seconds. Core managers take `now` as a parameter instead of
// reading a clock, so tests can drive them with made-up times.
class SimulationClock
{
public:
    static double Now()
    {
        return std::chrono::duration<double>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
    }
};
}
