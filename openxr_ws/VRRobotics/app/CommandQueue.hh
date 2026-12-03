#pragma once

#include <memory>
#include <mutex>
#include <vector>

#include "core/controller/Bindings.hh"

namespace vr::app
{
// UI -> render thread requests (thread rule 2). Replaces the step 46 atomic
// flags (checkRequested_, startRequested_, ...).
struct Command
{
    enum class Type
    {
        CheckRuntime,
        StartVR,
        StopVR,
        Recenter,
        TestStereo,
        StartContinuousTest,
        StopContinuousTest,
        ReloadBindings,  // `bindings` holds the parsed file
    };

    Type type;
    std::shared_ptr<const core::BindingSet> bindings;
};

// Thread-safe FIFO. The Qt GUI thread pushes, the render thread drains it at
// the start of every frame.
class CommandQueue
{
public:
    // False once the queue is closed (plugin shutting down).
    bool Push(Command command)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (closed_)
            return false;
        commands_.push_back(std::move(command));
        return true;
    }

    std::vector<Command> Drain()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<Command> out;
        out.swap(commands_);
        return out;
    }

    void Close()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        closed_ = true;
        commands_.clear();
    }

private:
    std::mutex mutex_;
    std::vector<Command> commands_;
    bool closed_ = false;
};
}
