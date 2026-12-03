#include <algorithm>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>

#include "config/LegacyControlsConf.hh"
#include "config/ProfileLoader.hh"
#include "config/ProfileValidator.hh"
#include "config/RequirementChecker.hh"

#define REQUIRE(condition)                                                    \
    do                                                                        \
    {                                                                         \
        if (!(condition))                                                     \
        {                                                                     \
            std::cerr << "Failed at line " << __LINE__ << ": " #condition     \
                      << '\n';                                                \
            return 1;                                                         \
        }                                                                     \
    } while (false)

using namespace vr;
using namespace vr::config;
using L = core::LogicalInput;
using core::Action;

namespace
{
std::map<std::string, std::string> env;
const char *Env(const char *name)
{
    const auto found = env.find(name);
    return found == env.end() ? nullptr : found->second.c_str();
}

bool SameBindings(std::vector<core::Binding> a, std::vector<core::Binding> b)
{
    const auto key = [](const core::Binding &x)
    { return static_cast<int>(x.input) * 100 + static_cast<int>(x.action); };
    const auto less = [&](const core::Binding &x, const core::Binding &y)
    { return key(x) < key(y); };
    std::sort(a.begin(), a.end(), less);
    std::sort(b.begin(), b.end(), less);
    return a == b;
}

std::string Read(const std::string &path)
{
    std::ifstream file(path);
    std::stringstream text;
    text << file.rdbuf();
    return text.str();
}

void Print(const Messages &m)
{
    for (const auto &e : m.errors)
        std::cerr << "  error: " << e << '\n';
    for (const auto &w : m.warnings)
        std::cerr << "  warning: " << w << '\n';
}
}

int main()
{
    const std::string app = std::string(PROFILE_DIR) + "/app.yaml";

    // The shipped profile reproduces the built-in (step 46) behaviour.
    {
        Messages messages;
        const auto s = ProfileLoader::Load(app, "linux", Env, messages);
        Print(messages);
        REQUIRE(messages.Ok());
        REQUIRE(s.profileName == "quest3s_gazebo" && s.profilePath == app);
        REQUIRE(s.renderScale == 1.0f && s.fovOverscan == 0.15f && s.msaa == 4);
        REQUIRE(s.refreshHz == 90.0f && !s.vsync && !s.teleporting);
        REQUIRE(s.walkSpeed == 2.0 && s.sprintMultiplier == 2.5 &&
                s.turnRateDeg == 90.0 && s.rayDistance == 10.0);
        REQUIRE(s.requirements.loaded && s.requirements.osName == "ubuntu" &&
                s.requirements.osMinVersion == "22.04");
        const auto defaults = core::BindingSet::Default();
        REQUIRE(SameBindings(s.bindings.global, defaults.global));
        REQUIRE(SameBindings(s.bindings.Resolve(core::InteractionMode::Navigate),
                             defaults.Resolve(core::InteractionMode::Navigate)));
        REQUIRE(s.devices.size() == 1 && s.fallbackDevice == "meta_quest_touch");
        const auto builtIn = core::DeviceProfile::MetaQuestTouch();
        const auto &d = s.devices[0];
        REQUIRE(d.inputs == builtIn.inputs && d.gripPose == builtIn.gripPose &&
                d.aimPose == builtIn.aimPose && d.haptic == builtIn.haptic &&
                d.interactionProfile == builtIn.interactionProfile &&
                d.systemMatch == builtIn.systemMatch);
        REQUIRE(d.alsoSuggest.size() == 1 &&
                d.alsoSuggest[0].requiresExtension ==
                    "XR_META_touch_controller_plus");

        Messages validation;
        REQUIRE(ProfileValidator::Validate(s, "linux", validation));
        Print(validation);
        REQUIRE(validation.warnings.empty());
        // The OS is detected, not taken from the file.
        auto windowsOnly = s;
        windowsOnly.platformOs = "windows";
        Messages wrongOs;
        REQUIRE(!ProfileValidator::Validate(windowsOnly, "linux", wrongOs));

        const auto core = s.ToCore();
        REQUIRE(core.dashboard == core::DashboardMode::Wrist &&
                std::abs(core.locomotionSettings.config.turnRate -
                         1.5707963267948966) < 1e-12);
    }

    // Environment variables override the profile; bad values are ignored.
    {
        env = {{"GZ_OPENXR_RENDER_SCALE", "2"},
               {"GZ_OPENXR_MSAA", "banana"},
               {"GZ_OPENXR_FOV_OVERSCAN", "3"},
               {"GZ_OPENXR_VSYNC", "1"},
               {"GZ_OPENXR_DASHBOARD_MODE", "hud"}};
        Messages messages;
        const auto s = ProfileLoader::Load(app, "linux", Env, messages);
        REQUIRE(s.renderScale == 2.0f && s.msaa == 4 && s.fovOverscan == 0.15f);
        REQUIRE(s.vsync && s.dashboardMode == "hud");
        REQUIRE(messages.warnings.size() == 2);
        env.clear();
    }

    // A missing profile still gives complete, valid defaults.
    {
        Messages messages;
        const auto s = ProfileLoader::Load("/nonexistent/app.yaml", "linux",
                                           Env, messages);
        REQUIRE(messages.Ok() && !messages.warnings.empty());
        Messages validation;
        REQUIRE(ProfileValidator::Validate(s, "linux", validation));
    }

    // Bindings: modes, overrides and mistakes.
    {
        core::BindingSet set;
        Messages messages;
        REQUIRE(ProfileLoader::ParseBindings(
            "default_mode: navigate\n"
            "global: {stick_left: walk, stick_click_right: cycle_mode}\n"
            "modes:\n"
            "  navigate: {trigger_right: select}\n"
            "  grab: {trigger_right: grab}\n",
            set, messages));
        REQUIRE(set.Modes().size() == 2);
        const auto grab = set.Resolve(core::InteractionMode::Grab);
        REQUIRE(std::count(grab.begin(), grab.end(),
                           core::Binding{L::TriggerRight, Action::Grab}) == 1);

        Messages bad;
        REQUIRE(!ProfileLoader::ParseBindings(
            "global: {fly_button: walk, trigger_left: dance}\n"
            "modes: {swim: {trigger_right: select}}\n", set, bad));
        REQUIRE(bad.errors.size() == 3);

        Settings s;
        s.bindings.global.push_back({L::TriggerLeft, Action::Walk});
        Messages kind;
        REQUIRE(!ProfileValidator::Validate(s, "linux", kind));
    }

    // Legacy controls.conf (step 46 XRControlsTest cases).
    {
        std::vector<std::string> errors;
        const auto entries = LegacyControlsConf::Parse(
            "# comment\n"
            "pause = LeftStick   # inline comment\n"
            "Sprint = None\n"
            "Grab = RightGrip, X\n",
            errors);
        REQUIRE(errors.empty());
        int recenter = 0, grab = 0, pauseStick = 0, sprint = 0;
        for (const auto &e : entries)
        {
            recenter += e.action == Action::Recenter && e.input == L::SecondaryRight;
            grab += e.action == Action::Grab;
            pauseStick += e.action == Action::Pause && e.input == L::StickClickLeft;
            sprint += e.action == Action::Sprint;
        }
        REQUIRE(recenter == 1 && grab == 2 && pauseStick == 1 && sprint == 0);

        errors.clear();
        const auto partial = LegacyControlsConf::Parse(
            "Fly = A\nPause = Banana\nRecenter = Y\nno equals sign\n", errors);
        REQUIRE(errors.size() == 3);
        bool recenterOnY = false, pauseOnA = false;
        for (const auto &e : partial)
        {
            recenterOnY |= e.action == Action::Recenter && e.input == L::SecondaryLeft;
            pauseOnA |= e.action == Action::Pause && e.input == L::PrimaryRight;
        }
        REQUIRE(recenterOnY && pauseOnA);

        // The step 46 controls.conf converts to exactly the default bindings,
        // and is accepted through GZ_OPENXR_CONTROLS.
        errors.clear();
        const auto shipped = LegacyControlsConf::ToBindingSet(
            LegacyControlsConf::Parse(Read(LEGACY_CONTROLS_CONF), errors));
        REQUIRE(errors.empty());
        const auto defaults = core::BindingSet::Default();
        REQUIRE(SameBindings(shipped.Resolve(core::InteractionMode::Navigate),
                             defaults.Resolve(core::InteractionMode::Navigate)));

        env = {{"GZ_OPENXR_CONTROLS", LEGACY_CONTROLS_CONF}};
        Messages messages;
        const auto s = ProfileLoader::Load(app, "linux", Env, messages);
        REQUIRE(messages.Ok() && s.legacyControlsPath == LEGACY_CONTROLS_CONF);
        env.clear();
    }

    // Requirements.
    {
        REQUIRE(RequirementChecker::VersionAtLeast("22.04", "22.04"));
        REQUIRE(RequirementChecker::VersionAtLeast("24.04", "22.04"));
        REQUIRE(!RequirementChecker::VersionAtLeast("20.04", "22.04"));
        REQUIRE(RequirementChecker::VersionAtLeast("1.0.34", "1.0"));

        Requirements r;
        r.loaded = true;
        r.osName = "ubuntu";
        r.osMinVersion = "22.04";
        r.runtime = "wivrn";
        r.gzSim = "8";
        r.gpuVendor = "nvidia";
        SystemFacts facts{"ubuntu", "22.04", "1.0.34",
                          "/usr/share/openxr/1/openxr_wivrn.json", "8.9.0",
                          "nvidia", "580.196.11"};
        auto results = RequirementChecker::Run(r, facts);
        REQUIRE(results.size() == 5 && RequirementChecker::AllPassed(results));
        facts.osVersion = "20.04";
        facts.activeRuntime.clear();
        results = RequirementChecker::Run(r, facts);
        REQUIRE(!RequirementChecker::AllPassed(results));
        REQUIRE(!RequirementChecker::MustStop(r, results));
        r.enforce = "error";
        REQUIRE(RequirementChecker::MustStop(r, results));
    }

    std::cout << "Config tests passed\n";
    return 0;
}
