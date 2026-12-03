#pragma once

namespace vr::app
{
// Plugin lifecycle, owned by the render thread (REFACTOR.md section 7):
//
//   Idle --CheckRuntime--> RuntimeChecked
//   Idle / RuntimeChecked / Error --StartVR--> SessionStarting
//   SessionStarting --session READY--> Running
//   Running --session paused by the runtime--> SessionStarting
//   SessionStarting --init failed--> Error
//   SessionStarting / Running --StopVR or failure--> Stopping
//   Stopping / SessionStarting / Running --session destroyed--> Idle
//   Error --StopVR--> Idle
//
// Error -> SessionStarting (StartVR) is allowed so a failed start can be
// retried without pressing Stop first, as in step 46.
class PluginStateMachine
{
public:
    enum class State { Idle, RuntimeChecked, SessionStarting, Running, Stopping,
                       Error };
    enum class Event
    {
        RuntimeChecked,
        StartRequested,
        InitFailed,
        SessionReady,
        SessionPaused,
        StopRequested,
        SessionDestroyed,
    };

    static const char *Name(State state)
    {
        switch (state)
        {
            case State::Idle: return "Idle";
            case State::RuntimeChecked: return "RuntimeChecked";
            case State::SessionStarting: return "SessionStarting";
            case State::Running: return "Running";
            case State::Stopping: return "Stopping";
            case State::Error: return "Error";
        }
        return "?";
    }

    // Applies the event; false (and no change) when it is not allowed in the
    // current state.
    bool Handle(Event event)
    {
        const State next = Next(event);
        if (next == state_ && !Stays(event))
            return false;
        state_ = next;
        return true;
    }

    State Get() const { return state_; }
    // A session object exists (created, running or being stopped).
    bool HasSession() const
    {
        return state_ == State::SessionStarting || state_ == State::Running ||
               state_ == State::Stopping;
    }

private:
    // Events that are valid but keep the state.
    bool Stays(Event event) const
    {
        return (event == Event::RuntimeChecked && state_ == State::RuntimeChecked) ||
               (event == Event::StopRequested &&
                (state_ == State::Idle || state_ == State::RuntimeChecked ||
                 state_ == State::Stopping));
    }

    State Next(Event event) const
    {
        switch (event)
        {
            case Event::RuntimeChecked:
                return state_ == State::Idle ? State::RuntimeChecked : state_;
            case Event::StartRequested:
                return (state_ == State::Idle || state_ == State::RuntimeChecked ||
                        state_ == State::Error)
                    ? State::SessionStarting : state_;
            case Event::InitFailed:
                return state_ == State::SessionStarting ? State::Error : state_;
            case Event::SessionReady:
                return state_ == State::SessionStarting ? State::Running : state_;
            case Event::SessionPaused:
                return state_ == State::Running ? State::SessionStarting : state_;
            case Event::StopRequested:
                if (state_ == State::SessionStarting || state_ == State::Running)
                    return State::Stopping;
                return state_ == State::Error ? State::Idle : state_;
            case Event::SessionDestroyed:
                return HasSession() ? State::Idle : state_;
        }
        return state_;
    }

    State state_ = State::Idle;
};
}
