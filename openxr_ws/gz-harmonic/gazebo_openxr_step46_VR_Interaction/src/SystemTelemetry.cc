#include "SystemTelemetry.hh"

#include <cmath>
#include <dlfcn.h>
#include <fstream>
#include <sstream>
#include <string>

namespace
{
// Minimal NVML surface, resolved with dlsym.
struct NvmlUtilization
{
    unsigned int gpu;
    unsigned int memory;
};
struct NvmlMemory
{
    unsigned long long total;
    unsigned long long free;
    unsigned long long used;
};
using NvmlInit = int (*)();
using NvmlGetHandle = int (*)(unsigned int, void **);
using NvmlGetUtilization = int (*)(void *, NvmlUtilization *);
using NvmlGetMemory = int (*)(void *, NvmlMemory *);

NvmlGetUtilization g_getUtilization = nullptr;
NvmlGetMemory g_getMemory = nullptr;
}

SystemMonitor::SystemMonitor()
{
    nvml_ = dlopen("libnvidia-ml.so.1", RTLD_NOW);
    if (!nvml_)
        return;
    const auto init = reinterpret_cast<NvmlInit>(dlsym(nvml_, "nvmlInit_v2"));
    const auto getHandle = reinterpret_cast<NvmlGetHandle>(
        dlsym(nvml_, "nvmlDeviceGetHandleByIndex_v2"));
    g_getUtilization = reinterpret_cast<NvmlGetUtilization>(
        dlsym(nvml_, "nvmlDeviceGetUtilizationRates"));
    g_getMemory = reinterpret_cast<NvmlGetMemory>(
        dlsym(nvml_, "nvmlDeviceGetMemoryInfo"));
    if (!init || !getHandle || !g_getUtilization || init() != 0 ||
        getHandle(0, &gpuDevice_) != 0)
    {
        gpuDevice_ = nullptr;
        dlclose(nvml_);
        nvml_ = nullptr;
    }
}

SystemMonitor::~SystemMonitor()
{
    if (nvml_)
        dlclose(nvml_);
}

bool SystemMonitor::ReadCpu(uint64_t &busy, uint64_t &total) const
{
    std::ifstream stat("/proc/stat");
    std::string label;
    uint64_t user = 0, nice = 0, system = 0, idle = 0, iowait = 0, irq = 0,
             softirq = 0, steal = 0;
    if (!(stat >> label >> user >> nice >> system >> idle >> iowait >> irq >>
          softirq >> steal) || label != "cpu")
        return false;
    const uint64_t idleAll = idle + iowait;
    total = user + nice + system + idleAll + irq + softirq + steal;
    busy = total - idleAll;
    return true;
}

double SystemMonitor::CpuPercent(uint64_t busy0, uint64_t total0,
                                 uint64_t busy1, uint64_t total1)
{
    if (total1 <= total0 || busy1 < busy0)
        return 0.0;
    return 100.0 * static_cast<double>(busy1 - busy0) /
           static_cast<double>(total1 - total0);
}

void SystemMonitor::Sample(SystemState &state)
{
    uint64_t busy = 0, total = 0;
    if (ReadCpu(busy, total))
    {
        if (haveCpu_)
            state.cpuPercent = CpuPercent(lastBusy_, lastTotal_, busy, total);
        lastBusy_ = busy;
        lastTotal_ = total;
        haveCpu_ = true;
    }

    if (gpuDevice_ && g_getUtilization)
    {
        NvmlUtilization utilization{};
        if (g_getUtilization(gpuDevice_, &utilization) == 0)
            state.gpuPercent = utilization.gpu;
        NvmlMemory memory{};
        if (g_getMemory && g_getMemory(gpuDevice_, &memory) == 0)
        {
            state.gpuMemUsedMb = static_cast<double>(memory.used) / 1048576.0;
            state.gpuMemTotalMb = static_cast<double>(memory.total) / 1048576.0;
        }
    }
}

double SampleNetworkLatencyProbe::LatencyMs(double t)
{
    return 12.0 + 4.0 * std::sin(0.7 * t) + 1.5 * std::sin(3.1 * t);
}
