#pragma once

#include <cstdint>
#include <memory>

#include "Telemetry.hh"

// CPU and GPU load of this machine. CPU comes from /proc/stat; GPU from NVML,
// loaded at run time so the plugin also works without an NVIDIA driver (the
// GPU fields then stay at -1 and the dashboard shows n/a).
class SystemMonitor
{
public:
    SystemMonitor();
    ~SystemMonitor();
    SystemMonitor(const SystemMonitor &) = delete;
    SystemMonitor &operator=(const SystemMonitor &) = delete;

    // Updates cpuPercent, gpuPercent and the GPU memory fields only.
    void Sample(SystemState &state);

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

// Round-trip delay between the PC and the headset. WiVRn does not expose it
// to OpenXR applications, so the sample below is invented; a real probe can
// ping the headset or read WiVRn's statistics.
class NetworkLatencyProbe
{
public:
    virtual ~NetworkLatencyProbe() = default;
    virtual double LatencyMs(double timeSeconds) = 0;  // < 0 = unavailable
};

class SampleNetworkLatencyProbe : public NetworkLatencyProbe
{
public:
    double LatencyMs(double timeSeconds) override;
};
