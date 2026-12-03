#pragma once

#include <cstdint>
#include <memory>
#include <string>

#include "core/types/Telemetry.hh"

namespace vr
{
struct OsInfo
{
    std::string family;   // "linux" | "windows"
    std::string id;       // e.g. "ubuntu"
    std::string version;  // e.g. "22.04"
    std::string pretty;   // e.g. "Ubuntu 22.04.5 LTS"
};

// The OS-specific side of the OpenGL context the simulator renders with
// (GLX on Linux, WGL on Windows). Render thread only.
class IGraphicsContext
{
public:
    virtual ~IGraphicsContext() = default;

    virtual bool HasCurrentContext() const = 0;
    // Vendor / renderer / version of the current context, for the log.
    virtual std::string Describe() const = 0;

    // Remembers the context current on this thread for the XR session.
    virtual bool CaptureCurrent(std::string &error) = 0;
    virtual void Release() = 0;
    virtual bool IsCapturedContextCurrent() const = 0;
    // XrGraphicsBinding*KHR struct for XrSessionCreateInfo::next, valid
    // between CaptureCurrent() and Release().
    virtual const void *OpenXRGraphicsBinding() const = 0;

    // The GUI window whose vsync would otherwise pace the VR loop.
    virtual void SetPresentWindow(std::uintptr_t window) = 0;
    // Swap interval 0 on that window. Toolkits reset it on every
    // makeCurrent, so this runs every frame.
    virtual void DisableVsync() = 0;
};

// CPU / GPU load for the dashboard.
class ISystemTelemetry
{
public:
    virtual ~ISystemTelemetry() = default;
    // Updates cpuPercent, gpuPercent and the GPU memory fields only.
    virtual void Sample(core::SystemState &state) = 0;
};

// Everything that differs between operating systems. The backend is chosen at
// compile time (CMake: platform/linux or platform/windows).
class IPlatform
{
public:
    virtual ~IPlatform() = default;

    virtual OsInfo DetectOS() const = 0;
    // Per-user configuration directory ($XDG_CONFIG_HOME, %APPDATA%).
    virtual std::string ConfigDir() const = 0;
    // Active OpenXR runtime manifest ("" if none is configured).
    virtual std::string ActiveOpenXRRuntime() const = 0;
    virtual std::string GpuVendor() const = 0;
    virtual std::string GpuDriverVersion() const = 0;

    virtual std::unique_ptr<IGraphicsContext> CreateGraphicsContext() const = 0;
    virtual std::unique_ptr<ISystemTelemetry> CreateSystemTelemetry() const = 0;
};

// Implemented by the compiled platform backend.
std::unique_ptr<IPlatform> CreatePlatform();
}
