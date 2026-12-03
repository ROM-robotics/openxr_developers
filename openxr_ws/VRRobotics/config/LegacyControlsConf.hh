#pragma once

#include <string>
#include <vector>

#include "core/controller/Bindings.hh"

namespace vr::config
{
// Reader for the step 46 config/controls.conf format, kept so existing files
// keep working while users move to profiles/bindings/*.yaml:
//     Pause = A
//     Grab  = LeftGrip, RightGrip
//     Sprint = None            (unbinds the action)
// An action that is not mentioned keeps its default buttons.
namespace LegacyControlsConf
{
struct Entry
{
    core::Action action;
    core::LogicalInput input;
};

// Step 46 defaults (XRControls::DefaultBindings).
std::vector<Entry> Defaults();
std::vector<Entry> Parse(const std::string &text,
                         std::vector<std::string> &errors);
// Sticks walk/turn globally; every converted button goes to "navigate".
core::BindingSet ToBindingSet(const std::vector<Entry> &entries);
}
}
