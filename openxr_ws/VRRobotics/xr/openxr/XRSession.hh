#pragma once

#include <string>

#include <openxr/openxr.h>

namespace vr::xr
{
// XrSession, its LOCAL and VIEW reference spaces, and the session state
// machine (READY -> begin, STOPPING -> end, EXITING -> destroy).
class XRSession
{
public:
    enum class StateResult { None, Began, Ended, Exit, Error };

    ~XRSession() { Destroy(); }

    // `graphicsBinding` is the platform's XrGraphicsBinding*KHR.
    bool Create(XrInstance instance, XrSystemId system,
                const void *graphicsBinding, std::string &status);
    // LOCAL for the world, VIEW for the head-locked dashboard.
    bool CreateSpaces(std::string &status);
    void Destroy();

    StateResult OnStateChanged(XrSessionState state, std::string &status);
    // xrRequestExitSession; the session ends through the state events.
    bool RequestExit(std::string &status);
    // The runtime finished stopping after RequestExit.
    bool ExitComplete() const
    {
        return exitRequested_ && state_ == XR_SESSION_STATE_IDLE && !running_;
    }

    XrSession Handle() const { return session_; }
    XrSpace LocalSpace() const { return localSpace_; }
    XrSpace ViewSpace() const { return viewSpace_; }
    bool Running() const { return running_; }
    bool ExitRequested() const { return exitRequested_; }

private:
    XrSession session_ = XR_NULL_HANDLE;
    XrSpace localSpace_ = XR_NULL_HANDLE;
    XrSpace viewSpace_ = XR_NULL_HANDLE;
    XrSessionState state_ = XR_SESSION_STATE_UNKNOWN;
    bool running_ = false;
    bool exitRequested_ = false;
};
}
