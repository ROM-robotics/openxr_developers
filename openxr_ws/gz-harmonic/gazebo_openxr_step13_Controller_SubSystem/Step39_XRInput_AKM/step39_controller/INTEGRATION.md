# Step 39 integration into existing GazeboOpenXR project

Only the two XRInput files are complete. Integration snippets below require adapting member names to your project. Backup Step 38 first.

## A. XRRuntime.hh

Add header and member (or keep XRInput owned by GazeboOpenXR, but do not have two owners):

```cpp
// AKM ADD
#include "XRInput.hh"
// Inside XRRuntime private:
XRInput input_;
// AKM END
```

## B. XRRuntime.cc: after successful xrCreateInstance, BEFORE a session is started

```cpp
// AKM ADD
if (!input_.Initialize(instance_)) {
  status_ = input_.LastError();
  return false;
}
// AKM END
```

Important: your `Initialize()` can be called many times; only invoke once per instance. If `xrCreateInstance` occurs before this function, add there. If action initialization fails, destroy newly made instance through your existing cleanup.

## C. after `xrCreateSession`, BEFORE `PollEvents()` can call `xrBeginSession`

```cpp
// AKM ADD
if (!input_.AttachSession(session_)) {
  status_ = input_.LastError();
  // Existing error cleanup must destroy session after ResetSession().
  return false;
}
// AKM END
```

This is nonnegotiable: action attachment cannot happen after session starts. If `CreateSessionFromCurrentContext()` also creates reference space, attach after successful session creation and before announcing session ready.

## D. BeginXRFrame after valid predicted display time, when session running

```cpp
// AKM ADD
if (frameState.shouldRender && referenceSpace_ != XR_NULL_HANDLE) {
  if (!input_.Update(referenceSpace_, frameState.predictedDisplayTime)) {
    std::cerr << "[XRRuntime] Controller diagnostic failed: "
              << input_.LastError() << std::endl;
    // Do not skip xrEndFrame if xrBeginFrame has succeeded.
    // Do not destroy the XR session on transient controller tracking loss.
  }
}
// AKM END
```

Keep normal `xrLocateViews`, stereo rendering, swapchain copy and projection unchanged. The controller pose is in `referenceSpace_`, not Gazebo FLU yet. Invalid grip/aim is not a fatal session error. To update UI later, publish controller state via your existing thread-safe signals.

## E. Cleanup

Immediately before destroying an XR session:

```cpp
// AKM ADD
input_.ResetSession();
// AKM END
```

Immediately before destroying the OpenXR instance:

```cpp
// AKM ADD
input_.Destroy();
// AKM END
```

Keep `XRInput` on the same thread as your OpenXR API calls; don't call input operations directly from QML. On re-create of session on same instance, reuse action set but call AttachSession for new session.

## F. CMake

Ensure source belongs to the existing plugin target:

```cmake
# AKM ADD
# In the existing add_library(GazeboOpenXR ... ) source list:
src/XRInput.cc
# AKM END
```

Ensure the XRRuntimeSwapchainTest target (or other targets compiling XRRuntime.cc) also links in src/XRInput.cc and OpenXR loader. Otherwise unresolved symbols occur. Alternative: build XRInput as small separate static/object library linked by plugin and test targets.

## G. Diagnostic test

1. Start WiVRn and pair Quest 3S, turn on both controllers.
2. Start Gazebo and VR session.
3. Look for `[XRInput] Action set attached, controller spaces ready`.
4. Move both controllers and gently press triggers.
5. Logs every 90 `Update()` calls show `gripValid=1`, `aimValid=1`, `triggerActive=1` and changing trigger values. Print cadence is by frames, not a fixed second.
6. Confirm `Submitted layers: 1` and stereo view remain functional.

If poses remain inactive, inspect the current interaction profile through xrGetCurrentInteractionProfile after XR_TYPE_EVENT_DATA_INTERACTION_PROFILE_CHANGED; WiVRn may not map Oculus compatibility profile. Do not falsely claim disconnected device just from inactive action.

## Critical notes

- No `glFinish` or rendering changes in Step 39.
- No per-controller Gazebo-world conversion yet (Step 40).
- The implementation suggests Oculus Touch compatibility bindings and also enables/suggests `/interaction_profiles/meta/touch_controller_plus` when the runtime advertises `XR_META_touch_controller_plus`.
- OpenXR handles are owned by XRInput; teardown must precede xrDestroySession and xrDestroyInstance.
