#pragma once

#include <string>

#include "config/Settings.hh"

namespace vr::config
{
// Reads the YAML profile files (yaml-cpp). Paths inside app.yaml are relative
// to the directory of app.yaml. Every function reports problems in
// `messages` instead of throwing.
class ProfileLoader
{
public:
    // Built-in defaults -> app.yaml (+ requirements/<os>.yaml, device
    // profiles, bindings) -> GZ_OPENXR_* environment. `os` is the detected
    // OS family ("linux", "windows"). A missing profile file is a warning:
    // the built-in defaults are complete.
    static Settings Load(const std::string &profilePath, const std::string &os,
                         const Getenv &getenv, Messages &messages);

    static bool LoadApp(const std::string &path, Settings &settings,
                        Messages &messages);
    static bool LoadRequirements(const std::string &path,
                                 Requirements &requirements,
                                 Messages &messages);
    static bool LoadDevice(const std::string &path,
                           core::DeviceProfile &device, Messages &messages);
    // A .yaml file, or a legacy step 46 controls.conf (by extension).
    static bool LoadBindings(const std::string &path,
                             core::BindingSet &bindings, Messages &messages);
    static bool ParseBindings(const std::string &yaml,
                              core::BindingSet &bindings, Messages &messages);

    // Directory part of a path ("" for a bare file name).
    static std::string Directory(const std::string &path);
};
}
