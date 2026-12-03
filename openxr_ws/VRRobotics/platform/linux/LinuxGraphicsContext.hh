#pragma once

#include <cstdint>
#include <memory>
#include <string>

#include "interfaces/IPlatform.hh"

namespace vr::platform
{
// GLX side of the Gazebo GUI OpenGL context: the OpenXR Xlib graphics binding
// and the GUI window swap interval.
class LinuxGraphicsContext : public IGraphicsContext
{
public:
    LinuxGraphicsContext();
    ~LinuxGraphicsContext() override;

    bool HasCurrentContext() const override;
    std::string Describe() const override;
    bool CaptureCurrent(std::string &error) override;
    void Release() override;
    bool IsCapturedContextCurrent() const override;
    const void *OpenXRGraphicsBinding() const override;
    void SetPresentWindow(std::uintptr_t window) override { window_ = window; }
    void DisableVsync() override;

private:
    struct Binding;
    std::unique_ptr<Binding> binding_;
    void *context_ = nullptr;  // GLXContext of the session
    std::uintptr_t window_ = 0;
    bool vsyncReported_ = false;
};
}
