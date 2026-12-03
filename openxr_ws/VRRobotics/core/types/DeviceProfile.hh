#pragma once

#include <array>
#include <map>
#include <string>
#include <vector>

#include "core/types/InputFrame.hh"

namespace vr::core
{
// First stage of the controller mapping: physical input path -> logical
// input. Changing hardware means writing a new device profile; bindings and
// core logic stay the same. Plain data, read by the XR driver.
struct DeviceProfile
{
    struct ExtraProfile
    {
        std::string interactionProfile;
        std::string requiresExtension;  // empty = always suggested
    };

    std::string name;                     // e.g. "meta_quest_touch"
    std::vector<std::string> systemMatch; // substrings of the runtime system name
    std::string interactionProfile;
    std::vector<ExtraProfile> alsoSuggest;
    std::map<LogicalInput, std::string> inputs;
    std::array<std::string, 2> gripPose;  // left, right
    std::array<std::string, 2> aimPose;
    std::array<std::string, 2> haptic;

    // Same as profiles/devices/meta_quest_touch.yaml.
    static DeviceProfile MetaQuestTouch()
    {
        using L = LogicalInput;
        DeviceProfile p;
        p.name = "meta_quest_touch";
        p.systemMatch = {"Quest", "Oculus", "Meta"};
        p.interactionProfile = "/interaction_profiles/oculus/touch_controller";
        p.alsoSuggest = {{"/interaction_profiles/meta/touch_controller_plus",
                          "XR_META_touch_controller_plus"}};
        p.inputs = {
            {L::TriggerLeft, "/user/hand/left/input/trigger/value"},
            {L::TriggerRight, "/user/hand/right/input/trigger/value"},
            {L::GripLeft, "/user/hand/left/input/squeeze/value"},
            {L::GripRight, "/user/hand/right/input/squeeze/value"},
            {L::PrimaryLeft, "/user/hand/left/input/x/click"},
            {L::SecondaryLeft, "/user/hand/left/input/y/click"},
            {L::PrimaryRight, "/user/hand/right/input/a/click"},
            {L::SecondaryRight, "/user/hand/right/input/b/click"},
            {L::StickLeft, "/user/hand/left/input/thumbstick"},
            {L::StickRight, "/user/hand/right/input/thumbstick"},
            {L::StickClickLeft, "/user/hand/left/input/thumbstick/click"},
            {L::StickClickRight, "/user/hand/right/input/thumbstick/click"},
        };
        p.gripPose = {"/user/hand/left/input/grip/pose",
                      "/user/hand/right/input/grip/pose"};
        p.aimPose = {"/user/hand/left/input/aim/pose",
                     "/user/hand/right/input/aim/pose"};
        p.haptic = {"/user/hand/left/output/haptic",
                    "/user/hand/right/output/haptic"};
        return p;
    }
};
}
