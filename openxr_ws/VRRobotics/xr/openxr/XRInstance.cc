#include "xr/openxr/XRInstance.hh"

#define XR_USE_GRAPHICS_API_OPENGL
#include <openxr/openxr_platform.h>

#include <algorithm>
#include <cstring>
#include <sstream>

namespace vr::xr
{
std::string Failure(const std::string &what, XrResult result)
{
    return what + " failed: " + std::to_string(static_cast<int>(result));
}

bool XRInstance::Create(const std::vector<std::string> &optional,
                        std::string &status)
{
    if (instance_ != XR_NULL_HANDLE)
        return true;

    uint32_t count = 0;
    XrResult result =
        xrEnumerateInstanceExtensionProperties(nullptr, 0, &count, nullptr);
    if (XR_FAILED(result))
    {
        status = Failure("Extension enumeration", result);
        return false;
    }
    std::vector<XrExtensionProperties> extensions(
        count, {XR_TYPE_EXTENSION_PROPERTIES});
    result = xrEnumerateInstanceExtensionProperties(nullptr, count, &count,
                                                    extensions.data());
    if (XR_FAILED(result))
    {
        status = Failure("Extension properties", result);
        return false;
    }
    const auto available = [&](const std::string &name)
    {
        return std::any_of(extensions.begin(), extensions.end(),
                           [&](const XrExtensionProperties &e)
                           { return name == e.extensionName; });
    };
    if (!available(XR_KHR_OPENGL_ENABLE_EXTENSION_NAME))
    {
        status = "OpenGL extension not supported";
        return false;
    }

    std::vector<std::string> names{XR_KHR_OPENGL_ENABLE_EXTENSION_NAME};
    for (const auto &name : optional)
    {
        if (available(name) &&
            std::find(names.begin(), names.end(), name) == names.end())
            names.push_back(name);
    }
    std::vector<const char *> pointers;
    for (const auto &name : names)
        pointers.push_back(name.c_str());

    XrInstanceCreateInfo info{XR_TYPE_INSTANCE_CREATE_INFO};
    std::strncpy(info.applicationInfo.applicationName, "GazeboOpenXR",
                 XR_MAX_APPLICATION_NAME_SIZE - 1);
    info.applicationInfo.applicationVersion = 1;
    info.applicationInfo.apiVersion = XR_MAKE_VERSION(1, 0, 0);
    info.enabledExtensionCount = static_cast<uint32_t>(pointers.size());
    info.enabledExtensionNames = pointers.data();
    result = xrCreateInstance(&info, &instance_);
    if (XR_FAILED(result))
    {
        instance_ = XR_NULL_HANDLE;
        status = Failure("xrCreateInstance", result);
        return false;
    }
    enabled_ = std::set<std::string>(names.begin(), names.end());
    return true;
}

bool XRInstance::QuerySystem(std::string &status)
{
    XrInstanceProperties instanceProperties{XR_TYPE_INSTANCE_PROPERTIES};
    XrResult result = xrGetInstanceProperties(instance_, &instanceProperties);
    if (XR_FAILED(result))
    {
        status = Failure("xrGetInstanceProperties", result);
        return false;
    }

    XrSystemGetInfo systemInfo{XR_TYPE_SYSTEM_GET_INFO};
    systemInfo.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
    result = xrGetSystem(instance_, &systemInfo, &system_);
    if (XR_FAILED(result))
    {
        status = Failure("xrGetSystem", result);
        return false;
    }

    XrSystemProperties systemProperties{XR_TYPE_SYSTEM_PROPERTIES};
    result = xrGetSystemProperties(instance_, system_, &systemProperties);
    if (XR_FAILED(result))
    {
        status = Failure("xrGetSystemProperties", result);
        return false;
    }
    runtimeName_ = instanceProperties.runtimeName;
    systemName_ = systemProperties.systemName;

    uint32_t modeCount = 0;
    result = xrEnumerateEnvironmentBlendModes(
        instance_, system_, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, 0,
        &modeCount, nullptr);
    if (XR_FAILED(result))
    {
        status = Failure("Environment blend mode count", result);
        return false;
    }
    if (!modeCount)
    {
        status = Failure("Opaque environment blend mode unavailable",
                         XR_ERROR_ENVIRONMENT_BLEND_MODE_UNSUPPORTED);
        return false;
    }
    std::vector<XrEnvironmentBlendMode> modes(modeCount);
    result = xrEnumerateEnvironmentBlendModes(
        instance_, system_, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,
        modeCount, &modeCount, modes.data());
    if (XR_FAILED(result))
    {
        status = Failure("Environment blend mode enumeration", result);
        return false;
    }
    if (modeCount > modes.size())
    {
        status = Failure("Invalid environment blend mode count",
                         XR_ERROR_SIZE_INSUFFICIENT);
        return false;
    }
    modes.resize(modeCount);
    if (std::find(modes.begin(), modes.end(), XR_ENVIRONMENT_BLEND_MODE_OPAQUE) ==
        modes.end())
    {
        status = Failure("Opaque environment blend mode unavailable",
                         XR_ERROR_ENVIRONMENT_BLEND_MODE_UNSUPPORTED);
        return false;
    }

    PFN_xrGetOpenGLGraphicsRequirementsKHR getRequirements = nullptr;
    result = xrGetInstanceProcAddr(
        instance_, "xrGetOpenGLGraphicsRequirementsKHR",
        reinterpret_cast<PFN_xrVoidFunction *>(&getRequirements));
    if (XR_FAILED(result) || !getRequirements)
    {
        status = Failure("OpenGL function lookup",
                         XR_FAILED(result) ? result
                                           : XR_ERROR_FUNCTION_UNSUPPORTED);
        return false;
    }
    XrGraphicsRequirementsOpenGLKHR requirements{
        XR_TYPE_GRAPHICS_REQUIREMENTS_OPENGL_KHR};
    result = getRequirements(instance_, system_, &requirements);
    if (XR_FAILED(result))
    {
        status = Failure("OpenGL graphics requirements", result);
        return false;
    }

    std::ostringstream output;
    output << "Runtime: " << runtimeName_ << "\nSystem: " << systemName_
           << "\nOpenGL Extension: Supported"
           << "\nMinimum OpenGL: "
           << XR_VERSION_MAJOR(requirements.minApiVersionSupported) << "."
           << XR_VERSION_MINOR(requirements.minApiVersionSupported)
           << "\nMaximum Tested OpenGL: "
           << XR_VERSION_MAJOR(requirements.maxApiVersionSupported) << "."
           << XR_VERSION_MINOR(requirements.maxApiVersionSupported)
           << "\nOpenXR Runtime Ready";
    status = output.str();
    return true;
}

void XRInstance::Destroy()
{
    if (instance_ != XR_NULL_HANDLE)
        xrDestroyInstance(instance_);
    instance_ = XR_NULL_HANDLE;
    system_ = XR_NULL_SYSTEM_ID;
    enabled_.clear();
    runtimeName_.clear();
    systemName_.clear();
}
}
