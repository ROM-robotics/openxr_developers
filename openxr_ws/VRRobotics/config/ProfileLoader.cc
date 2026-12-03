#include "config/ProfileLoader.hh"

#include <filesystem>
#include <fstream>
#include <sstream>

#include <yaml-cpp/yaml.h>

#include "config/LegacyControlsConf.hh"

namespace vr::config
{
namespace
{
namespace fs = std::filesystem;

std::string Resolve(const std::string &base, const std::string &path)
{
    if (path.empty() || fs::path(path).is_absolute() || base.empty())
        return path;
    return (fs::path(base) / path).lexically_normal().string();
}

template <typename T>
void Read(const YAML::Node &node, const char *key, T &target,
          const std::string &where, Messages &messages)
{
    if (!node || !node[key])
        return;
    try
    {
        target = node[key].as<T>();
    }
    catch (const YAML::Exception &error)
    {
        messages.errors.push_back(where + "." + key + ": " + error.what());
    }
}

bool LoadFile(const std::string &path, YAML::Node &root, Messages &messages)
{
    try
    {
        root = YAML::LoadFile(path);
        return true;
    }
    catch (const YAML::BadFile &)
    {
        messages.errors.push_back(path + ": cannot be read");
    }
    catch (const YAML::Exception &error)
    {
        messages.errors.push_back(path + ": " + error.what());
    }
    return false;
}

bool ParseBindingMap(const YAML::Node &map, const std::string &where,
                     std::vector<core::Binding> &out, Messages &messages)
{
    if (!map || map.IsNull())
        return true;
    if (!map.IsMap())
    {
        messages.errors.push_back(where + " must be a map of input: action");
        return false;
    }
    bool ok = true;
    for (const auto &entry : map)
    {
        if (!entry.second.IsScalar())
        {
            messages.errors.push_back(where + ": '" +
                                      entry.first.as<std::string>() +
                                      "' needs one action name");
            ok = false;
            continue;
        }
        const auto input = entry.first.as<std::string>();
        const auto action = entry.second.as<std::string>();
        core::LogicalInput li{};
        core::Action ac{};
        if (!core::ParseLogicalInput(input, li))
        {
            messages.errors.push_back(where + ": unknown input '" + input + "'");
            ok = false;
            continue;
        }
        if (!core::ParseAction(action, ac))
        {
            messages.errors.push_back(where + ": unknown action '" + action + "'");
            ok = false;
            continue;
        }
        out.push_back({li, ac});
    }
    return ok;
}
}

std::string ProfileLoader::Directory(const std::string &path)
{
    return fs::path(path).parent_path().string();
}

bool ProfileLoader::LoadApp(const std::string &path, Settings &s,
                            Messages &messages)
{
    YAML::Node root;
    if (!LoadFile(path, root, messages))
        return false;
    const auto errorsBefore = messages.errors.size();
    s.profilePath = path;
    const std::string base = Directory(path);

    Read(root["profile"], "name", s.profileName, "profile", messages);
    Read(root["profile"], "version", s.profileVersion, "profile", messages);
    Read(root["platform"], "os", s.platformOs, "platform", messages);
    Read(root["simulator"], "backend", s.simulatorBackend, "simulator", messages);

    const auto xr = root["xr"];
    Read(xr, "backend", s.xrBackend, "xr", messages);
    Read(xr, "device", s.device, "xr", messages);
    Read(xr, "expected_device", s.expectedDevice, "xr", messages);
    std::string deviceProfile, bindings;
    Read(xr, "device_profile", deviceProfile, "xr", messages);
    Read(xr, "bindings", bindings, "xr", messages);
    if (!bindings.empty())
        s.bindingsPath = Resolve(base, bindings);

    const auto g = root["graphics"];
    Read(g, "stereo", s.stereo, "graphics", messages);
    Read(g, "render_scale", s.renderScale, "graphics", messages);
    Read(g, "fov_overscan", s.fovOverscan, "graphics", messages);
    Read(g, "msaa", s.msaa, "graphics", messages);
    Read(g, "refresh_hz", s.refreshHz, "graphics", messages);
    Read(g, "vsync", s.vsync, "graphics", messages);

    const auto f = root["features"];
    Read(f, "controller", s.controller, "features", messages);
    Read(f, "interaction", s.interaction, "features", messages);
    Read(f, "grasping", s.grasping, "features", messages);
    Read(f, "teleporting", s.teleporting, "features", messages);
    Read(f, "locomotion", s.locomotion, "features", messages);
    Read(f, "haptic", s.haptic, "features", messages);
    Read(f, "dashboard", s.dashboard, "features", messages);

    const auto l = root["locomotion"];
    Read(l, "walk_speed", s.walkSpeed, "locomotion", messages);
    Read(l, "sprint_multiplier", s.sprintMultiplier, "locomotion", messages);
    Read(l, "turn_rate_deg", s.turnRateDeg, "locomotion", messages);
    Read(l, "deadzone", s.deadzone, "locomotion", messages);
    Read(root["interaction"], "ray_distance", s.rayDistance, "interaction",
         messages);

    const auto v = root["visualization"];
    Read(v, "dashboard_mode", s.dashboardMode, "visualization", messages);
    Read(v, "dashboard_source", s.dashboardSource, "visualization", messages);
    Read(v, "dashboard_model", s.dashboardModel, "visualization", messages);
    Read(v, "selection_color", s.selectionColor, "visualization", messages);
    Read(root["logging"], "level", s.logLevel, "logging", messages);
    if (s.logLevel == "debug")
        s.selectDebug = true;

    // Device profiles: the configured one is the fallback; with device: auto
    // every devices/*.yaml is a candidate for detection.
    std::vector<core::DeviceProfile> devices;
    if (!deviceProfile.empty())
    {
        core::DeviceProfile device;
        if (LoadDevice(Resolve(base, deviceProfile), device, messages))
        {
            s.fallbackDevice = device.name;
            devices.push_back(device);
        }
    }
    const fs::path devicesDir = fs::path(base) / "devices";
    std::error_code ec;
    if (fs::is_directory(devicesDir, ec))
    {
        for (const auto &entry : fs::directory_iterator(devicesDir, ec))
        {
            if (entry.path().extension() != ".yaml")
                continue;
            core::DeviceProfile device;
            Messages ignored;
            if (LoadDevice(entry.path().string(), device, ignored))
            {
                bool known = false;
                for (const auto &d : devices)
                    known |= d.name == device.name;
                if (!known)
                    devices.push_back(device);
            }
        }
    }
    if (!devices.empty())
        s.devices = devices;
    return messages.errors.size() == errorsBefore;
}

bool ProfileLoader::LoadRequirements(const std::string &path, Requirements &r,
                                     Messages &messages)
{
    YAML::Node root;
    if (!LoadFile(path, root, messages))
        return false;
    const auto errorsBefore = messages.errors.size();
    r.path = path;
    Read(root, "enforce", r.enforce, "requirements", messages);
    Read(root["os"], "name", r.osName, "os", messages);
    Read(root["os"], "min_version", r.osMinVersion, "os", messages);
    Read(root["openxr"], "loader_min_version", r.loaderMinVersion, "openxr",
         messages);
    Read(root["openxr"], "runtime", r.runtime, "openxr", messages);
    Read(root["simulator"], "gz_sim", r.gzSim, "simulator", messages);
    Read(root["gpu"], "vendor", r.gpuVendor, "gpu", messages);
    Read(root["gpu"], "check_flatpak_gl_matches_driver", r.checkFlatpakGl,
         "gpu", messages);
    r.loaded = messages.errors.size() == errorsBefore;
    return r.loaded;
}

bool ProfileLoader::LoadDevice(const std::string &path,
                               core::DeviceProfile &device, Messages &messages)
{
    YAML::Node root;
    if (!LoadFile(path, root, messages))
        return false;
    const auto errorsBefore = messages.errors.size();
    device = {};
    device.name = fs::path(path).stem().string();
    Read(root, "name", device.name, path, messages);
    Read(root, "interaction_profile", device.interactionProfile, path, messages);
    Read(root, "system_match", device.systemMatch, path, messages);
    for (const auto &extra : root["also_suggest"])
    {
        core::DeviceProfile::ExtraProfile e;
        Read(extra, "interaction_profile", e.interactionProfile, path, messages);
        Read(extra, "requires_extension", e.requiresExtension, path, messages);
        device.alsoSuggest.push_back(e);
    }
    if (const auto inputs = root["inputs"])
    {
        for (const auto &entry : inputs)
        {
            const auto name = entry.first.as<std::string>();
            if (!entry.second.IsScalar())
            {
                messages.errors.push_back(path + ": input '" + name +
                                          "' needs one path");
                continue;
            }
            core::LogicalInput input{};
            if (!core::ParseLogicalInput(name, input))
            {
                messages.errors.push_back(path + ": unknown input '" + name + "'");
                continue;
            }
            device.inputs[input] = entry.second.as<std::string>();
        }
    }
    const auto poses = root["poses"];
    Read(poses, "grip_left", device.gripPose[0], path, messages);
    Read(poses, "grip_right", device.gripPose[1], path, messages);
    Read(poses, "aim_left", device.aimPose[0], path, messages);
    Read(poses, "aim_right", device.aimPose[1], path, messages);
    Read(root["haptics"], "left", device.haptic[0], path, messages);
    Read(root["haptics"], "right", device.haptic[1], path, messages);
    return messages.errors.size() == errorsBefore;
}

bool ProfileLoader::ParseBindings(const std::string &yaml,
                                  core::BindingSet &bindings,
                                  Messages &messages)
{
    YAML::Node root;
    try
    {
        root = YAML::Load(yaml);
    }
    catch (const YAML::Exception &error)
    {
        messages.errors.push_back(std::string("bindings: ") + error.what());
        return false;
    }
    if (!root.IsMap())
    {
        messages.errors.push_back("bindings: expected a map with global/modes");
        return false;
    }
    core::BindingSet result;
    result.modes.clear();
    result.global.clear();
    bool ok = true;
    if (root["default_mode"])
    {
        const auto name = root["default_mode"].as<std::string>();
        if (!core::ParseMode(name, result.defaultMode))
        {
            messages.errors.push_back("bindings: unknown default_mode '" +
                                      name + "'");
            ok = false;
        }
    }
    ok &= ParseBindingMap(root["global"], "bindings.global", result.global,
                          messages);
    if (const auto modes = root["modes"])
    {
        for (const auto &entry : modes)
        {
            const auto name = entry.first.as<std::string>();
            core::InteractionMode mode{};
            if (!core::ParseMode(name, mode))
            {
                messages.errors.push_back("bindings: unknown mode '" + name + "'");
                ok = false;
                continue;
            }
            ok &= ParseBindingMap(entry.second, "bindings.modes." + name,
                                  result.modes[mode], messages);
        }
    }
    if (ok)
        bindings = result;
    return ok;
}

bool ProfileLoader::LoadBindings(const std::string &path,
                                 core::BindingSet &bindings, Messages &messages)
{
    std::ifstream file(path);
    if (!file)
    {
        messages.errors.push_back(path + ": cannot be read");
        return false;
    }
    std::stringstream text;
    text << file.rdbuf();
    if (fs::path(path).extension() == ".conf")
    {
        std::vector<std::string> errors;
        bindings = LegacyControlsConf::ToBindingSet(
            LegacyControlsConf::Parse(text.str(), errors));
        for (const auto &error : errors)
            messages.warnings.push_back(path + ": " + error);
        messages.warnings.push_back(
            path + ": legacy controls.conf read and converted; move to "
                   "profiles/bindings/*.yaml");
        return true;
    }
    return ParseBindings(text.str(), bindings, messages);
}

Settings ProfileLoader::Load(const std::string &profilePath,
                             const std::string &os, const Getenv &getenv,
                             Messages &messages)
{
    Settings settings;
    if (profilePath.empty() || !fs::exists(profilePath))
    {
        messages.warnings.push_back(
            "No profile at '" + profilePath + "'; using built-in defaults");
    }
    else
    {
        LoadApp(profilePath, settings, messages);
        const auto requirements = fs::path(Directory(profilePath)) /
            "requirements" / (os + ".yaml");
        if (fs::exists(requirements))
            LoadRequirements(requirements.string(), settings.requirements,
                             messages);
        else
            messages.warnings.push_back("No requirements file " +
                                        requirements.string());
    }

    ApplyEnvironment(settings, getenv, messages);

    // The legacy controls.conf (GZ_OPENXR_CONTROLS) still works during the
    // transition and wins over the YAML bindings.
    const std::string bindingsFile = !settings.legacyControlsPath.empty()
        ? settings.legacyControlsPath : settings.bindingsPath;
    if (!bindingsFile.empty())
    {
        core::BindingSet bindings;
        if (LoadBindings(bindingsFile, bindings, messages))
            settings.bindings = bindings;
        else
            messages.warnings.push_back("Bindings " + bindingsFile +
                                        " not usable; built-in defaults kept");
    }
    return settings;
}
}
