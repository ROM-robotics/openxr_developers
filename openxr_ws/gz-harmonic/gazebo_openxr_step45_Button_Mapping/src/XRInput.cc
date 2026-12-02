// AKM ADD
#include "XRInput.hh"
#include <cstdio>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

bool XRInput::Check(XrResult result, const char *where)
{
    if (XR_SUCCEEDED(result)) return true;
    std::snprintf(lastError_.data(), lastError_.size(),
                  "%s returned XrResult %d", where, static_cast<int>(result));
    std::cerr << "[XRInput] " << lastError_.data() << '\n';
    return false;
}

XrPath XRInput::Path(const char *path)
{
    XrPath output = XR_NULL_PATH;
    if (!Check(xrStringToPath(instance_, path, &output), path))
        return XR_NULL_PATH;
    return output;
}

bool XRInput::CreatePoseAction(const char *name, const char *localized,
                                XrAction *action)
{
    XrActionCreateInfo info{XR_TYPE_ACTION_CREATE_INFO};
    info.actionType = XR_ACTION_TYPE_POSE_INPUT;
    std::snprintf(info.actionName, sizeof(info.actionName), "%s", name);
    std::snprintf(info.localizedActionName,
                  sizeof(info.localizedActionName), "%s", localized);
    info.countSubactionPaths = static_cast<uint32_t>(handPaths_.size());
    info.subactionPaths = handPaths_.data();
    return Check(xrCreateAction(actionSet_, &info, action), "xrCreateAction(pose)");
}

bool XRInput::CreateAction(const char *name, const char *localized,
                           XrActionType type, XrAction *action)
{
    XrActionCreateInfo info{XR_TYPE_ACTION_CREATE_INFO};
    info.actionType = type;
    std::snprintf(info.actionName, sizeof(info.actionName), "%s", name);
    std::snprintf(info.localizedActionName,
                  sizeof(info.localizedActionName), "%s", localized);
    info.countSubactionPaths = static_cast<uint32_t>(handPaths_.size());
    info.subactionPaths = handPaths_.data();
    return Check(xrCreateAction(actionSet_, &info, action), name);
}

bool XRInput::Vibrate(unsigned int hand, float amplitude, float seconds)
{
    if (!attached_ || hand >= handPaths_.size())
        return false;
    XrHapticVibration vibration{XR_TYPE_HAPTIC_VIBRATION};
    vibration.amplitude = amplitude < 0.0f ? 0.0f : (amplitude > 1.0f ? 1.0f : amplitude);
    vibration.duration = static_cast<XrDuration>(seconds * 1e9);
    vibration.frequency = XR_FREQUENCY_UNSPECIFIED;
    XrHapticActionInfo info{XR_TYPE_HAPTIC_ACTION_INFO};
    info.action = hapticAction_;
    info.subactionPath = handPaths_[hand];
    if (!Check(xrApplyHapticFeedback(
            session_, &info, reinterpret_cast<const XrHapticBaseHeader *>(&vibration)),
            "xrApplyHapticFeedback"))
        return false;
    std::cout << "[XRInput] haptic " << (hand == 0 ? "left" : "right")
              << " amplitude=" << vibration.amplitude << " duration="
              << seconds << " s" << std::endl;
    return true;
}

bool XRInput::Initialize(XrInstance instance, bool metaTouchPlusProfileAvailable)
{
    if (instance == XR_NULL_HANDLE) return false;
    if (actionSet_ != XR_NULL_HANDLE) return instance == instance_;
    instance_ = instance;

    handPaths_[0] = Path("/user/hand/left");
    handPaths_[1] = Path("/user/hand/right");
    if (!handPaths_[0] || !handPaths_[1]) { Destroy(); return false; }

    XrActionSetCreateInfo setInfo{XR_TYPE_ACTION_SET_CREATE_INFO};
    std::snprintf(setInfo.actionSetName, sizeof(setInfo.actionSetName),
                  "gazebo_vr_input");
    std::snprintf(setInfo.localizedActionSetName,
                  sizeof(setInfo.localizedActionSetName), "Gazebo VR Input");
    setInfo.priority = 0;
    if (!Check(xrCreateActionSet(instance_, &setInfo, &actionSet_),
               "xrCreateActionSet")) { Destroy(); return false; }

    if (!CreatePoseAction("hand_grip", "Hand grip pose", &gripAction_) ||
        !CreatePoseAction("hand_aim", "Hand aim pose", &aimAction_))
    { Destroy(); return false; }

    XrActionCreateInfo triggerInfo{XR_TYPE_ACTION_CREATE_INFO};
    triggerInfo.actionType = XR_ACTION_TYPE_FLOAT_INPUT;
    std::snprintf(triggerInfo.actionName,
                  sizeof(triggerInfo.actionName), "trigger_value");
    std::snprintf(triggerInfo.localizedActionName,
                  sizeof(triggerInfo.localizedActionName), "Trigger value");
    triggerInfo.countSubactionPaths = 2;
    triggerInfo.subactionPaths = handPaths_.data();
    if (!Check(xrCreateAction(actionSet_, &triggerInfo, &triggerAction_),
               "xrCreateAction(trigger)")) { Destroy(); return false; }

    XrActionCreateInfo squeezeInfo{XR_TYPE_ACTION_CREATE_INFO};
    squeezeInfo.actionType = XR_ACTION_TYPE_FLOAT_INPUT;
    std::snprintf(squeezeInfo.actionName,
                  sizeof(squeezeInfo.actionName), "squeeze_value");
    std::snprintf(squeezeInfo.localizedActionName,
                  sizeof(squeezeInfo.localizedActionName), "Grip button value");
    squeezeInfo.countSubactionPaths = 2;
    squeezeInfo.subactionPaths = handPaths_.data();
    if (!Check(xrCreateAction(actionSet_, &squeezeInfo, &squeezeAction_),
               "xrCreateAction(squeeze)")) { Destroy(); return false; }

    if (!CreateAction("thumbstick", "Thumbstick", XR_ACTION_TYPE_VECTOR2F_INPUT,
                      &thumbstickAction_) ||
        !CreateAction("primary_button", "X / A button",
                      XR_ACTION_TYPE_BOOLEAN_INPUT, &primaryAction_) ||
        !CreateAction("secondary_button", "Y / B button",
                      XR_ACTION_TYPE_BOOLEAN_INPUT, &secondaryAction_) ||
        !CreateAction("thumbstick_click", "Thumbstick click",
                      XR_ACTION_TYPE_BOOLEAN_INPUT, &thumbstickClickAction_) ||
        !CreateAction("haptic", "Haptic feedback",
                      XR_ACTION_TYPE_VIBRATION_OUTPUT, &hapticAction_))
    { Destroy(); return false; }

    // Compatibility binding. Runtime may expose a different current profile;
    // inspect XR_TYPE_EVENT_DATA_INTERACTION_PROFILE_CHANGED at runtime.
    const XrPath profile = Path("/interaction_profiles/oculus/touch_controller");
    if (!profile) { Destroy(); return false; }
    std::vector<XrActionSuggestedBinding> bindings;
    for (const auto *hand : {"left", "right"})
    {
        const auto makePath = [&](const char *suffix) {
            const std::string path = std::string("/user/hand/") + hand + suffix;
            return Path(path.c_str());
        };
        auto grip = makePath("/input/grip/pose");
        auto aim = makePath("/input/aim/pose");
        auto trigger = makePath("/input/trigger/value");
        auto squeeze = makePath("/input/squeeze/value");
        auto stick = makePath("/input/thumbstick");
        auto stickClick = makePath("/input/thumbstick/click");
        // Left controller: X and Y. Right controller: A and B.
        auto primary = makePath(std::string(hand) == "left"
                                    ? "/input/x/click" : "/input/a/click");
        auto secondary = makePath(std::string(hand) == "left"
                                      ? "/input/y/click" : "/input/b/click");
        auto haptic = makePath("/output/haptic");
        if (!grip || !aim || !trigger || !squeeze || !stick || !stickClick || !primary || !secondary ||
            !haptic) { Destroy(); return false; }
        bindings.push_back({gripAction_, grip});
        bindings.push_back({aimAction_, aim});
        bindings.push_back({triggerAction_, trigger});
        bindings.push_back({squeezeAction_, squeeze});
        bindings.push_back({thumbstickAction_, stick});
        bindings.push_back({thumbstickClickAction_, stickClick});
        bindings.push_back({primaryAction_, primary});
        bindings.push_back({secondaryAction_, secondary});
        bindings.push_back({hapticAction_, haptic});
    }
    XrInteractionProfileSuggestedBinding suggestions{
        XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING};
    suggestions.interactionProfile = profile;
    suggestions.countSuggestedBindings = static_cast<uint32_t>(bindings.size());
    suggestions.suggestedBindings = bindings.data();
    if (!Check(xrSuggestInteractionProfileBindings(instance_, &suggestions),
               "xrSuggestInteractionProfileBindings"))
    { Destroy(); return false; }

    if (metaTouchPlusProfileAvailable)
    {
        const XrPath metaTouchPlusProfile =
            Path("/interaction_profiles/meta/touch_controller_plus");
        if (!metaTouchPlusProfile) { Destroy(); return false; }
        suggestions.interactionProfile = metaTouchPlusProfile;
        if (!Check(xrSuggestInteractionProfileBindings(instance_, &suggestions),
                   "xrSuggestInteractionProfileBindings(Meta Touch Plus)"))
        { Destroy(); return false; }
        std::cout << "[XRInput] Meta Touch Plus bindings ready" << std::endl;
    }

    std::cout << "[XRInput] Action set and Oculus Touch bindings ready"
              << std::endl;
    return true;
}

bool XRInput::AttachSession(XrSession session)
{
    if (session == XR_NULL_HANDLE || actionSet_ == XR_NULL_HANDLE) return false;
    if (attached_) return session_ == session;
    session_ = session;
    XrSessionActionSetsAttachInfo attach{XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO};
    attach.countActionSets = 1;
    attach.actionSets = &actionSet_;
    if (!Check(xrAttachSessionActionSets(session_, &attach),
               "xrAttachSessionActionSets"))
    { session_ = XR_NULL_HANDLE; return false; }
    attached_ = true;

    XrPosef identity{};
    identity.orientation.w = 1.0f;
    for (unsigned int i = 0; i < 2; ++i)
    {
        XrActionSpaceCreateInfo spaceInfo{XR_TYPE_ACTION_SPACE_CREATE_INFO};
        spaceInfo.subactionPath = handPaths_[i];
        spaceInfo.poseInActionSpace = identity;
        spaceInfo.action = gripAction_;
        if (!Check(xrCreateActionSpace(session_, &spaceInfo, &gripSpaces_[i]),
                   "xrCreateActionSpace(grip)"))
        { ResetSession(); return false; }
        spaceInfo.action = aimAction_;
        if (!Check(xrCreateActionSpace(session_, &spaceInfo, &aimSpaces_[i]),
                   "xrCreateActionSpace(aim)"))
        { ResetSession(); return false; }
    }
    std::cout << "[XRInput] Action set attached, controller spaces ready"
              << std::endl;
    return true;
}

bool XRInput::Update(XrSpace baseSpace, XrTime predictedDisplayTime)
{
    if (!attached_ || baseSpace == XR_NULL_HANDLE || !predictedDisplayTime)
        return false;

    XrActiveActionSet active{actionSet_, XR_NULL_PATH};
    XrActionsSyncInfo sync{XR_TYPE_ACTIONS_SYNC_INFO};
    sync.countActiveActionSets = 1;
    sync.activeActionSets = &active;
    if (!Check(xrSyncActions(session_, &sync), "xrSyncActions")) return false;
    if (!initialProfilesLogged_)
    {
        LogCurrentInteractionProfiles();
        initialProfilesLogged_ = true;
    }

    constexpr XrSpaceLocationFlags required =
        XR_SPACE_LOCATION_POSITION_VALID_BIT |
        XR_SPACE_LOCATION_ORIENTATION_VALID_BIT;
    for (unsigned int i = 0; i < 2; ++i)
    {
        auto &hand = handStates_[i];
        hand = HandState{};
        XrActionStateGetInfo getInfo{XR_TYPE_ACTION_STATE_GET_INFO};
        getInfo.action = gripAction_;
        getInfo.subactionPath = handPaths_[i];
        XrActionStatePose gripActive{XR_TYPE_ACTION_STATE_POSE};
        if (!Check(xrGetActionStatePose(session_, &getInfo, &gripActive),
                   "xrGetActionStatePose(grip)")) return false;
        getInfo.action = aimAction_;
        XrActionStatePose aimActive{XR_TYPE_ACTION_STATE_POSE};
        if (!Check(xrGetActionStatePose(session_, &getInfo, &aimActive),
                   "xrGetActionStatePose(aim)")) return false;

        if (gripActive.isActive)
        {
            XrSpaceLocation location{XR_TYPE_SPACE_LOCATION};
            if (!Check(xrLocateSpace(gripSpaces_[i], baseSpace,
                                    predictedDisplayTime, &location),
                       "xrLocateSpace(grip)")) return false;
            hand.gripValid = (location.locationFlags & required) == required;
            if (hand.gripValid) hand.gripPose = location.pose;
        }
        if (aimActive.isActive)
        {
            XrSpaceLocation location{XR_TYPE_SPACE_LOCATION};
            if (!Check(xrLocateSpace(aimSpaces_[i], baseSpace,
                                    predictedDisplayTime, &location),
                       "xrLocateSpace(aim)")) return false;
            hand.aimValid = (location.locationFlags & required) == required;
            if (hand.aimValid) hand.aimPose = location.pose;
        }

        getInfo.action = triggerAction_;
        XrActionStateFloat trigger{XR_TYPE_ACTION_STATE_FLOAT};
        if (!Check(xrGetActionStateFloat(session_, &getInfo, &trigger),
                   "xrGetActionStateFloat(trigger)")) return false;
        hand.triggerActive = trigger.isActive == XR_TRUE;
        hand.trigger = hand.triggerActive ? trigger.currentState : 0.0f;

        getInfo.action = squeezeAction_;
        XrActionStateFloat squeeze{XR_TYPE_ACTION_STATE_FLOAT};
        if (!Check(xrGetActionStateFloat(session_, &getInfo, &squeeze),
                   "xrGetActionStateFloat(squeeze)")) return false;
        hand.squeezeActive = squeeze.isActive == XR_TRUE;
        hand.squeeze = hand.squeezeActive ? squeeze.currentState : 0.0f;

        getInfo.action = thumbstickAction_;
        XrActionStateVector2f stick{XR_TYPE_ACTION_STATE_VECTOR2F};
        if (!Check(xrGetActionStateVector2f(session_, &getInfo, &stick),
                   "xrGetActionStateVector2f(thumbstick)")) return false;
        hand.stickActive = stick.isActive == XR_TRUE;
        hand.stickX = hand.stickActive ? stick.currentState.x : 0.0f;
        hand.stickY = hand.stickActive ? stick.currentState.y : 0.0f;

        getInfo.action = thumbstickClickAction_;
        XrActionStateBoolean click{XR_TYPE_ACTION_STATE_BOOLEAN};
        if (!Check(xrGetActionStateBoolean(session_, &getInfo, &click),
                   "xrGetActionStateBoolean(thumbstick click)")) return false;
        hand.stickClick = click.isActive == XR_TRUE &&
                          click.currentState == XR_TRUE;

        const auto readButton = [&](XrAction action, const char *where)
        {
            getInfo.action = action;
            XrActionStateBoolean state{XR_TYPE_ACTION_STATE_BOOLEAN};
            if (!Check(xrGetActionStateBoolean(session_, &getInfo, &state),
                       where))
                return false;
            return state.isActive == XR_TRUE && state.currentState == XR_TRUE;
        };
        hand.primary = readButton(primaryAction_, "primary button");
        hand.secondary = readButton(secondaryAction_, "secondary button");
    }
    LogOncePerSecond();
    return true;
}

void XRInput::LogCurrentInteractionProfiles()
{
    if (instance_ == XR_NULL_HANDLE || session_ == XR_NULL_HANDLE)
        return;

    for (unsigned int i = 0; i < handPaths_.size(); ++i)
    {
        XrInteractionProfileState profileState{
            XR_TYPE_INTERACTION_PROFILE_STATE};
        const XrResult result = xrGetCurrentInteractionProfile(
            session_, handPaths_[i], &profileState);
        const char *hand = i == 0 ? "Left" : "Right";
        if (!Check(result, "xrGetCurrentInteractionProfile"))
        {
            std::cerr << "[XRInput] " << hand
                      << " interaction profile unavailable\n";
            continue;
        }

        if (profileState.interactionProfile == XR_NULL_PATH)
        {
            std::cout << "[XRInput] " << hand
                      << " interaction profile: <none>" << std::endl;
            continue;
        }

        char path[XR_MAX_PATH_LENGTH]{};
        uint32_t length = 0;
        if (Check(xrPathToString(instance_, profileState.interactionProfile,
                                 sizeof(path), &length, path),
                  "xrPathToString"))
        {
            std::cout << "[XRInput] " << hand
                      << " interaction profile: " << path << std::endl;
        }
    }
}

void XRInput::LogOncePerSecond()
{
    const auto now = std::chrono::steady_clock::now();
    if (lastLogTime_.time_since_epoch().count() != 0 &&
        now - lastLogTime_ < std::chrono::seconds(1))
        return;
    lastLogTime_ = now;

    for (unsigned int i = 0; i < 2; ++i)
    {
        const auto &h = handStates_[i];
        std::cout << "[XRInput] " << (i == 0 ? "Left" : "Right")
                  << " gripValid=" << h.gripValid;
        if (h.gripValid)
            std::cout << " gripXYZ=(" << h.gripPose.position.x << ','
                      << h.gripPose.position.y << ','
                      << h.gripPose.position.z << ')'
                      << " gripQuatXYZW=(" << h.gripPose.orientation.x << ','
                      << h.gripPose.orientation.y << ','
                      << h.gripPose.orientation.z << ','
                      << h.gripPose.orientation.w << ')';
        std::cout << " aimValid=" << h.aimValid;
        if (h.aimValid)
            std::cout << " aimXYZ=(" << h.aimPose.position.x << ','
                      << h.aimPose.position.y << ','
                      << h.aimPose.position.z << ')'
                      << " aimQuatXYZW=(" << h.aimPose.orientation.x << ','
                      << h.aimPose.orientation.y << ','
                      << h.aimPose.orientation.z << ','
                      << h.aimPose.orientation.w << ')';
        std::cout << " triggerActive=" << h.triggerActive
                  << " trigger=" << h.trigger
                  << " squeeze=" << h.squeeze;
        std::cout << std::endl;
    }
}

void XRInput::ResetSession()
{
    for (auto &space : gripSpaces_)
    {
        if (space != XR_NULL_HANDLE) xrDestroySpace(space);
        space = XR_NULL_HANDLE;
    }
    for (auto &space : aimSpaces_)
    {
        if (space != XR_NULL_HANDLE) xrDestroySpace(space);
        space = XR_NULL_HANDLE;
    }
    handStates_ = {};
    attached_ = false;
    initialProfilesLogged_ = false;
    session_ = XR_NULL_HANDLE;
    lastLogTime_ = {};
}

void XRInput::Destroy()
{
    ResetSession();
    if (squeezeAction_ != XR_NULL_HANDLE) xrDestroyAction(squeezeAction_);
    if (primaryAction_ != XR_NULL_HANDLE) xrDestroyAction(primaryAction_);
    if (secondaryAction_ != XR_NULL_HANDLE) xrDestroyAction(secondaryAction_);
    primaryAction_ = secondaryAction_ = XR_NULL_HANDLE;
    if (hapticAction_ != XR_NULL_HANDLE) xrDestroyAction(hapticAction_);
    if (thumbstickClickAction_ != XR_NULL_HANDLE)
        xrDestroyAction(thumbstickClickAction_);
    if (thumbstickAction_ != XR_NULL_HANDLE) xrDestroyAction(thumbstickAction_);
    hapticAction_ = thumbstickClickAction_ = thumbstickAction_ = XR_NULL_HANDLE;
    if (triggerAction_ != XR_NULL_HANDLE) xrDestroyAction(triggerAction_);
    if (aimAction_ != XR_NULL_HANDLE) xrDestroyAction(aimAction_);
    if (gripAction_ != XR_NULL_HANDLE) xrDestroyAction(gripAction_);
    squeezeAction_ = triggerAction_ = aimAction_ = gripAction_ = XR_NULL_HANDLE;
    if (actionSet_ != XR_NULL_HANDLE) xrDestroyActionSet(actionSet_);
    actionSet_ = XR_NULL_HANDLE;
    instance_ = XR_NULL_HANDLE;
}
// AKM END
