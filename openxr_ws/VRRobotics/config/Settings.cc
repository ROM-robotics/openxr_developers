#include "config/Settings.hh"

#include <cmath>
#include <cstdlib>
#include <sstream>

namespace vr::config
{
namespace
{
template <typename T>
std::string Text(const T &value)
{
    std::ostringstream out;
    out << value;
    return out.str();
}

bool ParseNumber(const char *text, double &value)
{
    if (!text || !*text)
        return false;
    char *end = nullptr;
    value = std::strtod(text, &end);
    return end && *end == '\0' && std::isfinite(value);
}
}

core::CoreSettings Settings::ToCore() const
{
    core::CoreSettings core;
    core.controller = controller;
    core.interaction = interaction;
    core.grasping = grasping;
    core.locomotion = locomotion;
    core.haptic = haptic;
    core.rayDistance = rayDistance;
    core.locomotionSettings.config.speed = walkSpeed;
    core.locomotionSettings.config.turnRate = turnRateDeg * M_PI / 180.0;
    core.locomotionSettings.config.deadzone = deadzone;
    core.locomotionSettings.sprintMultiplier = sprintMultiplier;
    core::ParseDashboardMode(dashboard ? dashboardMode : "off", core.dashboard);
    return core;
}

void Settings::Log(std::ostream &out) const
{
    out << "[Settings] profile " << profileName << " v" << profileVersion
        << " (" << (profilePath.empty() ? "built-in defaults" : profilePath)
        << ")\n"
        << "[Settings] backends: simulator=" << simulatorBackend
        << " xr=" << xrBackend << " device=" << device
        << " expected=" << (expectedDevice.empty() ? "-" : expectedDevice)
        << "\n[Settings] graphics: render_scale=" << renderScale
        << " fov_overscan=" << fovOverscan << " msaa=" << msaa
        << " refresh_hz=" << refreshHz << " vsync=" << vsync
        << "\n[Settings] features: controller=" << controller
        << " interaction=" << interaction << " grasping=" << grasping
        << " teleporting=" << teleporting << " locomotion=" << locomotion
        << " haptic=" << haptic << " dashboard=" << dashboard
        << "\n[Settings] locomotion: walk=" << walkSpeed
        << " m/s sprint=x" << sprintMultiplier << " turn=" << turnRateDeg
        << " deg/s deadzone=" << deadzone << " | ray=" << rayDistance << " m"
        << "\n[Settings] dashboard: mode=" << dashboardMode
        << " source=" << dashboardSource << " model=" << dashboardModel
        << " | selection=" << selectionColor << " | log=" << logLevel
        << "\n[Settings] bindings: "
        << (legacyControlsPath.empty()
                ? (bindingsPath.empty() ? std::string("built-in")
                                        : bindingsPath)
                : legacyControlsPath + " (legacy controls.conf)")
        << " | devices:";
    for (const auto &device : devices)
        out << ' ' << device.name;
    out << '\n';
    for (const auto &line : overrides)
        out << "[Settings] override " << line << '\n';
    out.flush();
}

void ApplyEnvironment(Settings &s, const Getenv &getenv, Messages &messages)
{
    const auto number = [&](const char *name, double min, double max,
                            auto apply)
    {
        const char *text = getenv(name);
        if (!text)
            return;
        double value = 0.0;
        if (ParseNumber(text, value) && value >= min && value <= max)
        {
            apply(value);
            s.overrides.push_back(std::string(name) + "=" + text + " (env)");
        }
        else
            messages.warnings.push_back(std::string(name) + "=" + text +
                                        " is invalid; ignored");
    };
    const auto text = [&](const char *name, std::string &target)
    {
        if (const char *value = getenv(name))
        {
            target = value;
            s.overrides.push_back(std::string(name) + "=" + value + " (env)");
        }
    };

    number("GZ_OPENXR_RENDER_SCALE", 1.0, 2.0,
           [&](double v) { s.renderScale = static_cast<float>(v); });
    number("GZ_OPENXR_FOV_OVERSCAN", 0.0, 1.0,
           [&](double v) { s.fovOverscan = static_cast<float>(v); });
    number("GZ_OPENXR_MSAA", 0.0, 16.0,
           [&](double v) { s.msaa = static_cast<unsigned int>(v); });
    number("GZ_OPENXR_REFRESH_HZ", 1.0, 1000.0,
           [&](double v) { s.refreshHz = static_cast<float>(v); });
    number("GZ_OPENXR_RAY_DISTANCE", 0.01, 1e6,
           [&](double v) { s.rayDistance = v; });
    if (getenv("GZ_OPENXR_VSYNC"))
    {
        s.vsync = true;
        s.overrides.push_back("GZ_OPENXR_VSYNC (env): window vsync kept");
    }
    if (getenv("GZ_OPENXR_SELECT_DEBUG"))
    {
        s.selectDebug = true;
        s.overrides.push_back("GZ_OPENXR_SELECT_DEBUG (env)");
    }
    text("GZ_OPENXR_DUMP_DIR", s.dumpDir);
    text("GZ_OPENXR_DASHBOARD_SOURCE", s.dashboardSource);
    text("GZ_OPENXR_DASHBOARD_MODEL", s.dashboardModel);
    text("GZ_OPENXR_DASHBOARD_MODE", s.dashboardMode);
    text("GZ_OPENXR_CONTROLS", s.legacyControlsPath);
    text("GZ_OPENXR_BINDINGS", s.bindingsPath);
}

std::string DefaultProfilePath(const Getenv &getenv)
{
    if (const char *path = getenv("GZ_OPENXR_PROFILE"))
        return path;
#ifdef VR_PROFILE_DIR
    return std::string(VR_PROFILE_DIR) + "/app.yaml";
#else
    return {};
#endif
}
}
