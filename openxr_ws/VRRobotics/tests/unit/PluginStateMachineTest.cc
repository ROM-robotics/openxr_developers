#include <iostream>

#include "app/CommandQueue.hh"
#include "app/PluginStateMachine.hh"

#define REQUIRE(condition)                                                    \
    do                                                                        \
    {                                                                         \
        if (!(condition))                                                     \
        {                                                                     \
            std::cerr << "Failed at line " << __LINE__ << ": " #condition     \
                      << '\n';                                                \
            return 1;                                                         \
        }                                                                     \
    } while (false)

using vr::app::PluginStateMachine;
using S = PluginStateMachine::State;
using E = PluginStateMachine::Event;

int main()
{
    // Normal lifecycle: check, start, ready, stop, destroyed.
    {
        PluginStateMachine m;
        REQUIRE(m.Get() == S::Idle && !m.HasSession());
        REQUIRE(m.Handle(E::RuntimeChecked) && m.Get() == S::RuntimeChecked);
        REQUIRE(m.Handle(E::StartRequested) && m.Get() == S::SessionStarting);
        REQUIRE(m.HasSession());
        REQUIRE(m.Handle(E::SessionReady) && m.Get() == S::Running);
        REQUIRE(!m.Handle(E::StartRequested) && m.Get() == S::Running);
        REQUIRE(m.Handle(E::SessionPaused) && m.Get() == S::SessionStarting);
        REQUIRE(m.Handle(E::SessionReady) && m.Get() == S::Running);
        REQUIRE(m.Handle(E::StopRequested) && m.Get() == S::Stopping);
        REQUIRE(m.HasSession());
        REQUIRE(!m.Handle(E::SessionReady) && m.Get() == S::Stopping);
        REQUIRE(m.Handle(E::SessionDestroyed) && m.Get() == S::Idle);
    }
    // A failed start goes to Error; Stop or a new Start leaves it.
    {
        PluginStateMachine m;
        REQUIRE(m.Handle(E::StartRequested) && m.Handle(E::InitFailed));
        REQUIRE(m.Get() == S::Error && !m.HasSession());
        REQUIRE(!m.Handle(E::SessionReady));
        REQUIRE(m.Handle(E::StopRequested) && m.Get() == S::Idle);
        REQUIRE(m.Handle(E::StartRequested) && m.Handle(E::InitFailed));
        REQUIRE(m.Handle(E::StartRequested) && m.Get() == S::SessionStarting);
    }
    // Stop without a session is accepted and stays Idle.
    {
        PluginStateMachine m;
        REQUIRE(m.Handle(E::StopRequested) && m.Get() == S::Idle);
        REQUIRE(!m.Handle(E::SessionDestroyed));
    }
    // The command queue keeps order and refuses commands once closed.
    {
        vr::app::CommandQueue queue;
        using T = vr::app::Command::Type;
        REQUIRE(queue.Push({T::StartVR, nullptr}) && queue.Push({T::StopVR, nullptr}));
        auto drained = queue.Drain();
        REQUIRE(drained.size() == 2 && drained[0].type == T::StartVR &&
                drained[1].type == T::StopVR);
        REQUIRE(queue.Drain().empty());
        queue.Close();
        REQUIRE(!queue.Push({T::CheckRuntime, nullptr}) && queue.Drain().empty());
    }
    std::cout << "PluginStateMachine tests passed\n";
    return 0;
}
