#pragma once

#include <string>

#include "config/Settings.hh"

namespace vr::config
{
// Checks that a loaded profile is complete and consistent, and that it fits
// the machine it runs on (the OS is detected, never trusted from the file).
class ProfileValidator
{
public:
    // `actualOs` is the detected OS family ("linux", "windows").
    static bool Validate(const Settings &settings, const std::string &actualOs,
                         Messages &messages);
};
}
