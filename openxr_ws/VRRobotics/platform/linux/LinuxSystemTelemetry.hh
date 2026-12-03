#pragma once

#include <cstdint>

#include "interfaces/IPlatform.hh"

namespace vr::platform
{
// CPU load from /proc/stat; GPU load and memory from NVML, loaded at run time
// so the plugin also works without an NVIDIA driver (the GPU fields then stay
// at -1 and the dashboard shows n/a).
class LinuxSystemTelemetry : public ISystemTelemetry
{
public:
    LinuxSystemTelemetry();
    ~LinuxSystemTelemetry() override;
    LinuxSystemTelemetry(const LinuxSystemTelemetry &) = delete;
    LinuxSystemTelemetry &operator=(const LinuxSystemTelemetry &) = delete;

    void Sample(core::SystemState &state) override;

    // Converts two /proc/stat samples to a percentage (exposed for tests).
    static double CpuPercent(uint64_t busy0, uint64_t total0, uint64_t busy1,
                             uint64_t total1);

private:
    bool ReadCpu(uint64_t &busy, uint64_t &total) const;

    uint64_t lastBusy_ = 0;
    uint64_t lastTotal_ = 0;
    bool haveCpu_ = false;
    void *nvml_ = nullptr;     // dlopen handle
    void *gpuDevice_ = nullptr;
};
}
