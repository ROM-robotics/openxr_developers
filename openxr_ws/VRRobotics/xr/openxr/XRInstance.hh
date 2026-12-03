#pragma once

#include <set>
#include <string>
#include <vector>

#include <openxr/openxr.h>

namespace vr::xr
{
// XrInstance + XrSystemId and the checks that need only them: OpenGL support,
// opaque stereo blend mode, OpenGL version requirements.
class XRInstance
{
public:
    ~XRInstance() { Destroy(); }

    // XR_KHR_opengl_enable is required; `optional` extensions are enabled
    // when the runtime offers them. On failure `status` says why.
    bool Create(const std::vector<std::string> &optional, std::string &status);
    // Instance/system properties, blend modes, OpenGL requirements. Fills
    // `status` with the summary shown in the GUI.
    bool QuerySystem(std::string &status);
    void Destroy();

    XrInstance Handle() const { return instance_; }
    XrSystemId System() const { return system_; }
    bool Enabled(const std::string &extension) const
    {
        return enabled_.count(extension) > 0;
    }
    const std::set<std::string> &EnabledExtensions() const { return enabled_; }
    const std::string &RuntimeName() const { return runtimeName_; }
    const std::string &SystemName() const { return systemName_; }

private:
    XrInstance instance_ = XR_NULL_HANDLE;
    XrSystemId system_ = XR_NULL_SYSTEM_ID;
    std::set<std::string> enabled_;
    std::string runtimeName_;
    std::string systemName_;
};

// "<what> failed: <XrResult>"
std::string Failure(const std::string &what, XrResult result);
}
