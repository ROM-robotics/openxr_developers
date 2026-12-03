#pragma once

#include "interfaces/IPlatform.hh"

namespace vr::platform
{
class LinuxPlatform : public IPlatform
{
public:
    OsInfo DetectOS() const override;
    std::string ConfigDir() const override;
    std::string ActiveOpenXRRuntime() const override;  // LinuxRuntimeDiscovery.cc
    std::string GpuVendor() const override;
    std::string GpuDriverVersion() const override;
    std::unique_ptr<IGraphicsContext> CreateGraphicsContext() const override;
    std::unique_ptr<ISystemTelemetry> CreateSystemTelemetry() const override;
};
}
