#pragma once

#include <string>

namespace vr::core
{
// Simulator-independent name of an object the user can point at. The Gazebo
// driver uses the top-level model name; other simulators map their own ids.
// An empty id means "nothing".
using EntityId = std::string;
}
