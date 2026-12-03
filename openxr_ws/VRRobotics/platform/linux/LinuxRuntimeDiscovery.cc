#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

#include "platform/linux/LinuxPlatform.hh"

namespace vr::platform
{
namespace
{
std::string Env(const char *name)
{
    const char *value = std::getenv(name);
    return value ? value : "";
}
}

// The OpenXR loader's search order on Linux: XR_RUNTIME_JSON, then
// active_runtime.json in $XDG_CONFIG_HOME, ~/.config, $XDG_CONFIG_DIRS and
// /etc/xdg. Returns "<manifest> (<runtime name>)".
std::string LinuxPlatform::ActiveOpenXRRuntime() const
{
    namespace fs = std::filesystem;
    std::vector<std::string> candidates;
    if (const auto json = Env("XR_RUNTIME_JSON"); !json.empty())
        candidates.push_back(json);
    const std::string suffix = "/openxr/1/active_runtime.json";
    if (const auto xdg = Env("XDG_CONFIG_HOME"); !xdg.empty())
        candidates.push_back(xdg + suffix);
    if (const auto home = Env("HOME"); !home.empty())
        candidates.push_back(home + "/.config" + suffix);
    std::stringstream dirs(Env("XDG_CONFIG_DIRS"));
    std::string dir;
    while (std::getline(dirs, dir, ':'))
        if (!dir.empty())
            candidates.push_back(dir + suffix);
    candidates.push_back("/etc/xdg" + suffix);

    for (const auto &path : candidates)
    {
        std::error_code ec;
        if (!fs::exists(path, ec))
            continue;
        std::ifstream file(path);
        std::stringstream text;
        text << file.rdbuf();
        std::smatch match;
        const std::string content = text.str();
        static const std::regex name("\"name\"\\s*:\\s*\"([^\"]*)\"");
        const std::string runtime =
            std::regex_search(content, match, name) ? match[1].str() : "?";
        return path + " (" + runtime + ")";
    }
    return {};
}
}
