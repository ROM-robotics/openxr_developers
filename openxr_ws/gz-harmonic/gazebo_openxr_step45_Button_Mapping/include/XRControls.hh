#pragma once

#include <string>
#include <vector>

#include "XRInput.hh"

// Which Quest button does what. Everything that decides a mapping lives in the
// table returned by DefaultBindings() (and in the optional controls.conf that
// overrides it), so changing a button never touches the rest of the code.

enum class Button
{
    LeftTrigger, RightTrigger, LeftGrip, RightGrip,
    X, Y, A, B,
    LeftStick, RightStick,
    Count
};

enum class Action
{
    Select,          // trigger: pick the object under the aim ray
    Grab,            // grip: hold the object under the aim ray
    Sprint,          // held: move faster with the left thumbstick
    Pause,           // toggle simulation pause / play
    Recenter,        // face forward from the current head pose
    ResetWorld,      // put every model back to its starting pose
    CycleDashboard,  // wrist -> head-locked -> off
    Count
};

struct Binding
{
    Action action;
    Button button;
};

// A button that went down in this update, and the hand it belongs to.
struct ButtonPress
{
    Action action;
    unsigned int hand;
};

class XRControls
{
public:
    XRControls() : bindings_(DefaultBindings()) {}

    static std::vector<Binding> DefaultBindings();

    // Text format, one line per action, '#' starts a comment:
    //     Pause = A
    //     Grab  = LeftGrip, RightGrip
    //     Sprint = None            (unbinds the action)
    // An action that is not mentioned keeps its default buttons. Lines that
    // cannot be understood are skipped and described in `errors`.
    static std::vector<Binding> Parse(const std::string &text,
                                      std::vector<std::string> &errors);
    // Loads a file, prints problems to stderr. False if it cannot be read.
    bool LoadFile(const std::string &path);

    // Call once per frame with the raw controller state. Returns the buttons
    // that were pressed since the previous call.
    std::vector<ButtonPress> Update(const XRInput::HandState &left,
                                    const XRInput::HandState &right);

    // Strongest value (0..1) over every button bound to the action.
    float Value(Action action) const;
    // The same, counting only buttons on one hand (0 = left, 1 = right).
    float HandValue(Action action, unsigned int hand) const;
    // `raw` with trigger and squeeze replaced by the Select and Grab values of
    // that hand, which is what object picking reads.
    XRInput::HandState Remap(const XRInput::HandState &raw,
                             unsigned int hand) const;

    static unsigned int HandOf(Button button);
    static const char *Name(Action action);
    static const char *Name(Button button);

    const std::vector<Binding> &Bindings() const { return bindings_; }
    void SetBindings(std::vector<Binding> bindings)
    {
        bindings_ = std::move(bindings);
    }

private:
    static constexpr float kPress = 0.6f;
    static constexpr float kRelease = 0.3f;
    static constexpr int kButtons = static_cast<int>(Button::Count);

    std::vector<Binding> bindings_;
    float value_[kButtons] = {};
    bool down_[kButtons] = {};
};
