#include "platform/linux/LinuxPlatform.hh"

#include <cstdlib>
#include <fstream>
#include <regex>
#include <string>

#include "platform/linux/LinuxGraphicsContext.hh"
#include "platform/linux/LinuxSystemTelemetry.hh"

namespace vr
{
std::unique_ptr<IPlatform> CreatePlatform()
{
    return std::make_unique<platform::LinuxPlatform>();
}
}

namespace vr::platform
{
namespace
{
std::string Unquote(std::string value)
{
    if (value.size() >= 2 && (value.front() == '"' || value.front() == '\''))
        value = value.substr(1, value.size() - 2);
    return value;
}
}

OsInfo LinuxPlatform::DetectOS() const
{
    OsInfo info;
    info.family = "linux";
    std::ifstream file("/etc/os-release");
    std::string line;
    while (std::getline(file, line))
    {
        const auto equals = line.find('=');
        if (equals == std::string::npos)
            continue;
        const auto key = line.substr(0, equals);
        const auto value = Unquote(line.substr(equals + 1));
        if (key == "ID")
            info.id = value;
        else if (key == "VERSION_ID")
            info.version = value;
        else if (key == "PRETTY_NAME")
            info.pretty = value;
    }
    return info;
}

std::string LinuxPlatform::ConfigDir() const
{
    if (const char *xdg = std::getenv("XDG_CONFIG_HOME"); xdg && *xdg)
        return xdg;
    if (const char *home = std::getenv("HOME"); home && *home)
        return std::string(home) + "/.config";
    return {};
}

std::string LinuxPlatform::GpuVendor() const
{
    return GpuDriverVersion().empty() ? "" : "nvidia";
}

std::string LinuxPlatform::GpuDriverVersion() const
{
    std::ifstream file("/proc/driver/nvidia/version");
    std::string line;
    std::getline(file, line);
    std::smatch match;
    static const std::regex version("Kernel Module\\s+([0-9.]+)");
    return std::regex_search(line, match, version) ? match[1].str() : "";
}

std::unique_ptr<IGraphicsContext> LinuxPlatform::CreateGraphicsContext() const
{
    return std::make_unique<LinuxGraphicsContext>();
}

std::unique_ptr<ISystemTelemetry> LinuxPlatform::CreateSystemTelemetry() const
{
    return std::make_unique<LinuxSystemTelemetry>();
}
}
