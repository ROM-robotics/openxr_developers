#pragma once

#include <string>

namespace vr::xr::quest
{
// Headset model from the runtime's system name, e.g. "Meta Quest 3S" ->
// "meta_quest_3s". Empty when the name does not identify a Quest (WiVRn, for
// example, may report its own name instead of the headset's).
std::string DetectModel(const std::string &systemName);
}
