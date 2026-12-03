#pragma once

#include <functional>
#include <ostream>
#include <string>
#include <vector>

#include "core/CoreEngine.hh"
#include "core/controller/Bindings.hh"
#include "core/types/DeviceProfile.hh"

namespace vr::config
{
struct Messages
{
    std::vector<std::string> errors;
    std::vector<std::string> warnings;
    bool Ok() const { return errors.empty(); }
};

// profiles/requirements/<os>.yaml
struct Requirements
{
    bool loaded = false;
    std::string path;
    std::string enforce = "warn";  // warn | error
    std::string osName;
    std::string osMinVersion;
    std::string loaderMinVersion;
    std::string runtime;
    std::string gzSim;
    std::string gpuVendor;
    bool checkFlatpakGl = false;
};

// Every tunable value in one place. Filled in this order:
//   built-in defaults (below) -> profile files -> GZ_OPENXR_* environment.
// Nothing else in the code base reads GZ_OPENXR_* variables.
struct Settings
{
    // profile
    std::string profilePath;          // empty: built-in defaults only
    std::string profileName = "builtin";
    int profileVersion = 1;
    std::string platformOs = "auto";
    std::string simulatorBackend = "gazebo_harmonic";
    std::string xrBackend = "openxr";
    std::string device = "auto";      // auto | device profile name
    std::string expectedDevice;
    std::string bindingsPath;
    std::string legacyControlsPath;   // GZ_OPENXR_CONTROLS (controls.conf)

    // graphics
    bool stereo = true;
    float renderScale = 1.0f;         // GZ_OPENXR_RENDER_SCALE, 1..2
    float fovOverscan = 0.15f;        // GZ_OPENXR_FOV_OVERSCAN, 0..1
    unsigned int msaa = 4;            // GZ_OPENXR_MSAA, 0..16
    float refreshHz = 90.0f;          // GZ_OPENXR_REFRESH_HZ
    bool vsync = false;               // GZ_OPENXR_VSYNC (set = keep vsync)

    // features
    bool controller = true;
    bool interaction = true;
    bool grasping = true;
    bool teleporting = false;
    bool locomotion = true;
    bool haptic = true;
    bool dashboard = true;

    // locomotion / interaction
    double walkSpeed = 2.0;
    double sprintMultiplier = 2.5;
    double turnRateDeg = 90.0;
    double deadzone = 0.15;
    double rayDistance = 10.0;        // GZ_OPENXR_RAY_DISTANCE

    // visualization
    std::string dashboardMode = "wrist";     // GZ_OPENXR_DASHBOARD_MODE
    std::string dashboardSource = "sample";  // GZ_OPENXR_DASHBOARD_SOURCE
    std::string dashboardModel = "robot";    // GZ_OPENXR_DASHBOARD_MODEL
    std::string selectionColor = "green";

    // logging / debugging
    std::string logLevel = "info";
    bool selectDebug = false;         // GZ_OPENXR_SELECT_DEBUG or level debug
    std::string dumpDir;              // GZ_OPENXR_DUMP_DIR

    core::BindingSet bindings = core::BindingSet::Default();
    std::vector<core::DeviceProfile> devices{core::DeviceProfile::MetaQuestTouch()};
    std::string fallbackDevice = "meta_quest_touch";
    Requirements requirements;

    // "key=value (source)" lines for the start-up log.
    std::vector<std::string> overrides;

    core::CoreSettings ToCore() const;
    void Log(std::ostream &out) const;
};

using Getenv = std::function<const char *(const char *)>;

// Applies GZ_OPENXR_* variables. Invalid values are reported and ignored.
void ApplyEnvironment(Settings &settings, const Getenv &getenv,
                      Messages &messages);

// Default profile file: GZ_OPENXR_PROFILE, else the installed profiles/app.yaml.
std::string DefaultProfilePath(const Getenv &getenv);
}
