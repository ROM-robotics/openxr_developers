#include "xr/openxr/XRActionSet.hh"

#include <cstdio>
#include <iostream>
#include <vector>

#include "xr/openxr/XRPoseConversion.hh"

namespace vr::xr
{
namespace
{
XrActionType TypeOf(core::LogicalInput input)
{
    using L = core::LogicalInput;
    switch (input)
    {
        case L::TriggerLeft:
        case L::TriggerRight:
        case L::GripLeft:
        case L::GripRight:
            return XR_ACTION_TYPE_FLOAT_INPUT;
        case L::StickLeft:
        case L::StickRight:
            return XR_ACTION_TYPE_VECTOR2F_INPUT;
        default:
            return XR_ACTION_TYPE_BOOLEAN_INPUT;
    }
}
}

bool XRActionSet::Check(XrResult result, const char *where)
{
    if (XR_SUCCEEDED(result))
        return true;
    std::snprintf(lastError_.data(), lastError_.size(),
                  "%s returned XrResult %d", where, static_cast<int>(result));
    std::cerr << "[XRInput] " << lastError_.data() << '\n';
    return false;
}

XrPath XRActionSet::Path(const std::string &path)
{
    XrPath output = XR_NULL_PATH;
    if (!Check(xrStringToPath(instance_, path.c_str(), &output), path.c_str()))
        return XR_NULL_PATH;
    return output;
}

bool XRActionSet::CreateAction(const std::string &name, XrActionType type,
                               bool perHand, XrAction *action)
{
    XrActionCreateInfo info{XR_TYPE_ACTION_CREATE_INFO};
    info.actionType = type;
    std::snprintf(info.actionName, sizeof(info.actionName), "%s", name.c_str());
    std::snprintf(info.localizedActionName, sizeof(info.localizedActionName),
                  "%s", name.c_str());
    if (perHand)
    {
        info.countSubactionPaths = static_cast<uint32_t>(handPaths_.size());
        info.subactionPaths = handPaths_.data();
    }
    return Check(xrCreateAction(actionSet_, &info, action), name.c_str());
}

bool XRActionSet::Initialize(XrInstance instance,
                             const core::DeviceProfile &device,
                             const std::set<std::string> &enabledExtensions)
{
    if (instance == XR_NULL_HANDLE)
        return false;
    if (actionSet_ != XR_NULL_HANDLE)
        return instance == instance_;
    instance_ = instance;

    handPaths_[0] = Path("/user/hand/left");
    handPaths_[1] = Path("/user/hand/right");
    if (!handPaths_[0] || !handPaths_[1])
    {
        Destroy();
        return false;
    }

    XrActionSetCreateInfo setInfo{XR_TYPE_ACTION_SET_CREATE_INFO};
    std::snprintf(setInfo.actionSetName, sizeof(setInfo.actionSetName),
                  "gazebo_vr_input");
    std::snprintf(setInfo.localizedActionSetName,
                  sizeof(setInfo.localizedActionSetName), "Gazebo VR Input");
    if (!Check(xrCreateActionSet(instance_, &setInfo, &actionSet_),
               "xrCreateActionSet"))
    {
        Destroy();
        return false;
    }

    std::vector<XrActionSuggestedBinding> bindings;
    if (!CreateAction("hand_grip", XR_ACTION_TYPE_POSE_INPUT, true,
                      &gripAction_) ||
        !CreateAction("hand_aim", XR_ACTION_TYPE_POSE_INPUT, true, &aimAction_))
    {
        Destroy();
        return false;
    }
    for (unsigned int hand = 0; hand < 2; ++hand)
    {
        const char *side = hand == 0 ? "left" : "right";
        if (!CreateAction(std::string("haptic_") + side,
                          XR_ACTION_TYPE_VIBRATION_OUTPUT, false,
                          &haptic_[hand]))
        {
            Destroy();
            return false;
        }
        const XrPath grip = Path(device.gripPose[hand]);
        const XrPath aim = Path(device.aimPose[hand]);
        const XrPath haptic = Path(device.haptic[hand]);
        if (!grip || !aim || !haptic)
        {
            Destroy();
            return false;
        }
        bindings.push_back({gripAction_, grip});
        bindings.push_back({aimAction_, aim});
        bindings.push_back({haptic_[hand], haptic});
    }
    for (const auto &[input, path] : device.inputs)
    {
        const int i = static_cast<int>(input);
        if (!CreateAction(core::Name(input), TypeOf(input), false, &inputs_[i]))
        {
            Destroy();
            return false;
        }
        const XrPath physical = Path(path);
        if (!physical)
        {
            Destroy();
            return false;
        }
        bindings.push_back({inputs_[i], physical});
        bound_[i] = true;
    }

    // Compatibility binding: the runtime may expose another profile and
    // reports it with XR_TYPE_EVENT_DATA_INTERACTION_PROFILE_CHANGED.
    std::vector<std::string> profiles{device.interactionProfile};
    for (const auto &extra : device.alsoSuggest)
    {
        if (extra.requiresExtension.empty() ||
            enabledExtensions.count(extra.requiresExtension))
            profiles.push_back(extra.interactionProfile);
    }
    for (const auto &profile : profiles)
    {
        XrInteractionProfileSuggestedBinding suggestions{
            XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING};
        suggestions.interactionProfile = Path(profile);
        suggestions.countSuggestedBindings =
            static_cast<uint32_t>(bindings.size());
        suggestions.suggestedBindings = bindings.data();
        if (!suggestions.interactionProfile ||
            !Check(xrSuggestInteractionProfileBindings(instance_, &suggestions),
                   "xrSuggestInteractionProfileBindings"))
        {
            Destroy();
            return false;
        }
    }
    std::cout << "[XRInput] Action set ready for device profile '"
              << device.name << "' (" << device.inputs.size()
              << " inputs, profiles:";
    for (const auto &profile : profiles)
        std::cout << ' ' << profile;
    std::cout << ")" << std::endl;
    return true;
}

bool XRActionSet::AttachSession(XrSession session)
{
    if (session == XR_NULL_HANDLE || actionSet_ == XR_NULL_HANDLE)
        return false;
    if (attached_)
        return session_ == session;
    session_ = session;
    XrSessionActionSetsAttachInfo attach{XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO};
    attach.countActionSets = 1;
    attach.actionSets = &actionSet_;
    if (!Check(xrAttachSessionActionSets(session_, &attach),
               "xrAttachSessionActionSets"))
    {
        session_ = XR_NULL_HANDLE;
        return false;
    }
    attached_ = true;

    XrPosef identity{};
    identity.orientation.w = 1.0f;
    for (unsigned int i = 0; i < 2; ++i)
    {
        XrActionSpaceCreateInfo info{XR_TYPE_ACTION_SPACE_CREATE_INFO};
        info.subactionPath = handPaths_[i];
        info.poseInActionSpace = identity;
        info.action = gripAction_;
        if (!Check(xrCreateActionSpace(session_, &info, &gripSpaces_[i]),
                   "xrCreateActionSpace(grip)"))
        {
            ResetSession();
            return false;
        }
        info.action = aimAction_;
        if (!Check(xrCreateActionSpace(session_, &info, &aimSpaces_[i]),
                   "xrCreateActionSpace(aim)"))
        {
            ResetSession();
            return false;
        }
    }
    std::cout << "[XRInput] Action set attached, controller spaces ready"
              << std::endl;
    return true;
}

bool XRActionSet::Sync(XrSpace baseSpace, XrTime time, core::InputFrame &frame)
{
    frame = {};
    if (!attached_ || baseSpace == XR_NULL_HANDLE || !time)
        return false;
    XrActiveActionSet active{actionSet_, XR_NULL_PATH};
    XrActionsSyncInfo sync{XR_TYPE_ACTIONS_SYNC_INFO};
    sync.countActiveActionSets = 1;
    sync.activeActionSets = &active;
    if (!Check(xrSyncActions(session_, &sync), "xrSyncActions"))
        return false;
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
        auto &hand = frame.hands[i];
        XrActionStateGetInfo get{XR_TYPE_ACTION_STATE_GET_INFO};
        get.subactionPath = handPaths_[i];
        for (const bool grip : {true, false})
        {
            get.action = grip ? gripAction_ : aimAction_;
            XrActionStatePose active{XR_TYPE_ACTION_STATE_POSE};
            if (!Check(xrGetActionStatePose(session_, &get, &active),
                       grip ? "xrGetActionStatePose(grip)"
                            : "xrGetActionStatePose(aim)"))
                return false;
            if (!active.isActive)
                continue;
            XrSpaceLocation location{XR_TYPE_SPACE_LOCATION};
            if (!Check(xrLocateSpace(grip ? gripSpaces_[i] : aimSpaces_[i],
                                     baseSpace, time, &location),
                       grip ? "xrLocateSpace(grip)" : "xrLocateSpace(aim)"))
                return false;
            const bool valid = (location.locationFlags & required) == required;
            (grip ? hand.gripValid : hand.aimValid) = valid;
            if (valid)
                (grip ? hand.grip : hand.aim) = ToGazebo(location.pose);
        }
    }

    for (int i = 0; i < core::kLogicalInputCount; ++i)
    {
        if (!bound_[i])
            continue;
        const auto input = static_cast<core::LogicalInput>(i);
        XrActionStateGetInfo get{XR_TYPE_ACTION_STATE_GET_INFO};
        get.action = inputs_[i];
        switch (TypeOf(input))
        {
            case XR_ACTION_TYPE_FLOAT_INPUT:
            {
                XrActionStateFloat state{XR_TYPE_ACTION_STATE_FLOAT};
                if (!Check(xrGetActionStateFloat(session_, &get, &state),
                           core::Name(input)))
                    return false;
                frame.Set(input, state.isActive ? state.currentState : 0.0f);
                break;
            }
            case XR_ACTION_TYPE_VECTOR2F_INPUT:
            {
                XrActionStateVector2f state{XR_TYPE_ACTION_STATE_VECTOR2F};
                if (!Check(xrGetActionStateVector2f(session_, &get, &state),
                           core::Name(input)))
                    return false;
                auto &stick =
                    frame.stick[input == core::LogicalInput::StickRight ? 1 : 0];
                stick = state.isActive
                    ? core::Axis2{state.currentState.x, state.currentState.y}
                    : core::Axis2{};
                break;
            }
            default:
            {
                XrActionStateBoolean state{XR_TYPE_ACTION_STATE_BOOLEAN};
                if (!Check(xrGetActionStateBoolean(session_, &get, &state),
                           core::Name(input)))
                    return false;
                frame.Set(input, state.isActive && state.currentState ? 1.0f
                                                                      : 0.0f);
            }
        }
    }
    LogOncePerSecond(frame);
    return true;
}

void XRActionSet::LogCurrentInteractionProfiles()
{
    if (instance_ == XR_NULL_HANDLE || session_ == XR_NULL_HANDLE)
        return;
    for (unsigned int i = 0; i < handPaths_.size(); ++i)
    {
        XrInteractionProfileState state{XR_TYPE_INTERACTION_PROFILE_STATE};
        const char *hand = i == 0 ? "Left" : "Right";
        if (!Check(xrGetCurrentInteractionProfile(session_, handPaths_[i], &state),
                   "xrGetCurrentInteractionProfile"))
        {
            std::cerr << "[XRInput] " << hand
                      << " interaction profile unavailable\n";
            continue;
        }
        if (state.interactionProfile == XR_NULL_PATH)
        {
            std::cout << "[XRInput] " << hand << " interaction profile: <none>"
                      << std::endl;
            continue;
        }
        char path[XR_MAX_PATH_LENGTH]{};
        uint32_t length = 0;
        if (Check(xrPathToString(instance_, state.interactionProfile,
                                 sizeof(path), &length, path),
                  "xrPathToString"))
            std::cout << "[XRInput] " << hand << " interaction profile: "
                      << path << std::endl;
    }
}

void XRActionSet::LogOncePerSecond(const core::InputFrame &frame)
{
    const auto now = std::chrono::steady_clock::now();
    if (lastLogTime_.time_since_epoch().count() != 0 &&
        now - lastLogTime_ < std::chrono::seconds(1))
        return;
    lastLogTime_ = now;
    using L = core::LogicalInput;
    for (unsigned int i = 0; i < 2; ++i)
    {
        const auto &h = frame.hands[i];
        std::cout << "[XRInput] " << (i == 0 ? "Left" : "Right")
                  << " gripValid=" << h.gripValid;
        if (h.gripValid)
            std::cout << " grip=(" << h.grip.Pos() << ')';
        std::cout << " aimValid=" << h.aimValid;
        if (h.aimValid)
            std::cout << " aim=(" << h.aim.Pos() << ')';
        std::cout << " trigger=" << frame.Value(i ? L::TriggerRight : L::TriggerLeft)
                  << " squeeze=" << frame.Value(i ? L::GripRight : L::GripLeft)
                  << std::endl;
    }
}

void XRActionSet::ResetSession()
{
    for (auto *spaces : {&gripSpaces_, &aimSpaces_})
    {
        for (auto &space : *spaces)
        {
            if (space != XR_NULL_HANDLE)
                xrDestroySpace(space);
            space = XR_NULL_HANDLE;
        }
    }
    attached_ = false;
    initialProfilesLogged_ = false;
    session_ = XR_NULL_HANDLE;
    lastLogTime_ = {};
}

void XRActionSet::Destroy()
{
    ResetSession();
    for (auto &action : inputs_)
    {
        if (action != XR_NULL_HANDLE)
            xrDestroyAction(action);
        action = XR_NULL_HANDLE;
    }
    bound_ = {};
    for (auto *action : {&gripAction_, &aimAction_, &haptic_[0], &haptic_[1]})
    {
        if (*action != XR_NULL_HANDLE)
            xrDestroyAction(*action);
        *action = XR_NULL_HANDLE;
    }
    if (actionSet_ != XR_NULL_HANDLE)
        xrDestroyActionSet(actionSet_);
    actionSet_ = XR_NULL_HANDLE;
    instance_ = XR_NULL_HANDLE;
}
}
