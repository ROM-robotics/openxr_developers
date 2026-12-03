#include "config/ProfileValidator.hh"

#include <algorithm>
#include <set>

#include "core/visualization/VisualizationState.hh"

namespace vr::config
{
namespace
{
template <typename T>
void Range(const char *name, T value, T min, T max, Messages &messages)
{
    if (value < min || value > max)
        messages.errors.push_back(std::string(name) + " = " +
                                  std::to_string(value) + " is outside [" +
                                  std::to_string(min) + ", " +
                                  std::to_string(max) + "]");
}

bool StartsWith(const std::string &text, const char *prefix)
{
    return text.rfind(prefix, 0) == 0;
}
}

bool ProfileValidator::Validate(const Settings &s, const std::string &actualOs,
                                Messages &messages)
{
    const auto errorsBefore = messages.errors.size();

    if (s.profileVersion != 1)
        messages.errors.push_back("profile.version " +
                                  std::to_string(s.profileVersion) +
                                  " is not supported (expected 1)");
    if (s.platformOs != "auto" && s.platformOs != actualOs)
        messages.errors.push_back("profile is for platform '" + s.platformOs +
                                  "' but this build runs on '" + actualOs + "'");
    if (s.simulatorBackend != "gazebo_harmonic")
        messages.errors.push_back("simulator.backend '" + s.simulatorBackend +
                                  "' is not built (available: gazebo_harmonic)");
    if (s.xrBackend != "openxr")
        messages.errors.push_back("xr.backend '" + s.xrBackend +
                                  "' is not built (available: openxr)");
    if (!s.stereo)
        messages.errors.push_back("graphics.stereo: only stereo is supported");

    Range("graphics.render_scale", s.renderScale, 1.0f, 2.0f, messages);
    Range("graphics.fov_overscan", s.fovOverscan, 0.0f, 1.0f, messages);
    Range("graphics.msaa", s.msaa, 0u, 16u, messages);
    Range("graphics.refresh_hz", s.refreshHz, 1.0f, 1000.0f, messages);
    Range("locomotion.walk_speed", s.walkSpeed, 0.0, 50.0, messages);
    Range("locomotion.sprint_multiplier", s.sprintMultiplier, 1.0, 20.0, messages);
    Range("locomotion.turn_rate_deg", s.turnRateDeg, 0.0, 1080.0, messages);
    Range("locomotion.deadzone", s.deadzone, 0.0, 0.95, messages);
    Range("interaction.ray_distance", s.rayDistance, 0.01, 1e6, messages);

    core::DashboardMode mode{};
    if (!core::ParseDashboardMode(s.dashboardMode, mode))
        messages.errors.push_back("visualization.dashboard_mode '" +
                                  s.dashboardMode + "' (wrist | hud | off)");
    if (s.dashboardSource != "sample" && s.dashboardSource != "gazebo")
        messages.errors.push_back("visualization.dashboard_source '" +
                                  s.dashboardSource + "' (sample | gazebo)");
    static const std::set<std::string> colors{"green", "yellow", "cyan",
                                              "blue", "red", "white"};
    if (!colors.count(s.selectionColor))
        messages.errors.push_back("visualization.selection_color '" +
                                  s.selectionColor + "' is unknown");
    if (s.logLevel != "info" && s.logLevel != "debug" && s.logLevel != "warn")
        messages.errors.push_back("logging.level '" + s.logLevel +
                                  "' (info | debug | warn)");
    if (s.teleporting)
        messages.warnings.push_back(
            "features.teleporting is not implemented yet (Phase 9); ignored");

    // Devices: physical paths must look like OpenXR paths.
    if (s.devices.empty())
        messages.errors.push_back("no device profile");
    bool deviceKnown = s.device == "auto";
    for (const auto &device : s.devices)
    {
        deviceKnown |= device.name == s.device;
        const std::string where = "device " + device.name;
        if (!StartsWith(device.interactionProfile, "/interaction_profiles/"))
            messages.errors.push_back(where + ": interaction_profile '" +
                                      device.interactionProfile + "'");
        for (const auto &[input, path] : device.inputs)
        {
            if (!StartsWith(path, "/user/"))
                messages.errors.push_back(where + ": " + core::Name(input) +
                                          " path '" + path + "'");
        }
        for (int hand = 0; hand < 2; ++hand)
        {
            if (!StartsWith(device.gripPose[hand], "/user/") ||
                !StartsWith(device.aimPose[hand], "/user/") ||
                !StartsWith(device.haptic[hand], "/user/"))
                messages.errors.push_back(where +
                                          ": grip/aim pose or haptic path missing");
        }
    }
    if (!deviceKnown)
        messages.errors.push_back("xr.device '" + s.device +
                                  "' has no device profile");

    // Bindings: kinds must match, and the input should exist on the device.
    const auto check = [&](const std::vector<core::Binding> &list,
                           const std::string &where)
    {
        for (const auto &binding : list)
        {
            if (!core::Compatible(binding.action, binding.input))
                messages.errors.push_back(
                    where + ": " + core::Name(binding.input) + " cannot drive '" +
                    core::Name(binding.action) + "' (axis actions need a stick)");
            for (const auto &device : s.devices)
            {
                if (!device.inputs.count(binding.input))
                    messages.warnings.push_back(
                        where + ": " + core::Name(binding.input) +
                        " is not on device " + device.name);
            }
        }
    };
    check(s.bindings.global, "bindings.global");
    for (const auto &[mode, list] : s.bindings.modes)
        check(list, std::string("bindings.modes.") + core::Name(mode));

    return messages.errors.size() == errorsBefore;
}
}
