#include "XRControls.hh"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <fstream>
#include <sstream>

namespace
{
constexpr const char *kActionNames[] = {
    "Select", "Grab", "Sprint", "Pause", "Recenter", "ResetWorld",
    "CycleDashboard"};
constexpr const char *kButtonNames[] = {
    "LeftTrigger", "RightTrigger", "LeftGrip", "RightGrip",
    "X", "Y", "A", "B", "LeftStick", "RightStick"};

std::string Lower(std::string text)
{
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return text;
}

std::string Trim(const std::string &text)
{
    const auto begin = text.find_first_not_of(" \t\r");
    if (begin == std::string::npos)
        return "";
    return text.substr(begin, text.find_last_not_of(" \t\r") - begin + 1);
}

template <typename Enum>
bool Find(const char *const *names, Enum count, const std::string &word,
          Enum &result)
{
    for (int i = 0; i < static_cast<int>(count); ++i)
    {
        if (Lower(names[i]) == Lower(word))
        {
            result = static_cast<Enum>(i);
            return true;
        }
    }
    return false;
}
}

std::vector<Binding> XRControls::DefaultBindings()
{
    return {
        {Action::Select, Button::RightTrigger},
        {Action::Grab, Button::LeftGrip},
        {Action::Grab, Button::RightGrip},
        {Action::Sprint, Button::LeftTrigger},
        {Action::Pause, Button::A},
        {Action::Recenter, Button::B},
        {Action::CycleDashboard, Button::X},
        {Action::ResetWorld, Button::Y},
    };
}

const char *XRControls::Name(Action action)
{
    return kActionNames[static_cast<int>(action)];
}

const char *XRControls::Name(Button button)
{
    return kButtonNames[static_cast<int>(button)];
}

unsigned int XRControls::HandOf(Button button)
{
    switch (button)
    {
        case Button::LeftTrigger:
        case Button::LeftGrip:
        case Button::X:
        case Button::Y:
        case Button::LeftStick:
            return 0;
        default:
            return 1;
    }
}

std::vector<Binding> XRControls::Parse(const std::string &text,
                                       std::vector<std::string> &errors)
{
    std::vector<Binding> result;
    std::vector<bool> mentioned(static_cast<int>(Action::Count), false);
    std::istringstream stream(text);
    std::string line;
    int number = 0;
    while (std::getline(stream, line))
    {
        ++number;
        line = Trim(line.substr(0, line.find('#')));
        if (line.empty())
            continue;
        const auto equals = line.find('=');
        Action action{};
        if (equals == std::string::npos ||
            !Find(kActionNames, Action::Count, Trim(line.substr(0, equals)),
                  action))
        {
            errors.push_back("line " + std::to_string(number) +
                             ": unknown action in '" + line + "'");
            continue;
        }

        std::vector<Binding> buttons;
        bool ok = true;
        std::istringstream list(line.substr(equals + 1));
        std::string word;
        while (std::getline(list, word, ','))
        {
            word = Trim(word);
            Button button{};
            if (Lower(word) == "none")
                continue;
            if (!Find(kButtonNames, Button::Count, word, button))
            {
                errors.push_back("line " + std::to_string(number) +
                                 ": unknown button '" + word + "'");
                ok = false;
                break;
            }
            buttons.push_back({action, button});
        }
        if (!ok)
            continue;
        // A later line for the same action replaces an earlier one.
        result.erase(std::remove_if(result.begin(), result.end(),
                         [&](const Binding &b) { return b.action == action; }),
                     result.end());
        result.insert(result.end(), buttons.begin(), buttons.end());
        mentioned[static_cast<int>(action)] = true;
    }

    for (const auto &binding : DefaultBindings())
    {
        if (!mentioned[static_cast<int>(binding.action)])
            result.push_back(binding);
    }
    return result;
}

bool XRControls::LoadFile(const std::string &path)
{
    std::ifstream file(path);
    if (!file)
        return false;
    std::stringstream text;
    text << file.rdbuf();
    std::vector<std::string> errors;
    bindings_ = Parse(text.str(), errors);
    for (const auto &error : errors)
        std::cerr << "[XRControls] " << path << ": " << error << std::endl;
    std::cout << "[XRControls] Loaded " << path << std::endl;
    return true;
}

std::vector<ButtonPress> XRControls::Update(const XRInput::HandState &left,
                                            const XRInput::HandState &right)
{
    const auto b = [](bool pressed) { return pressed ? 1.0f : 0.0f; };
    value_[static_cast<int>(Button::LeftTrigger)] = left.trigger;
    value_[static_cast<int>(Button::RightTrigger)] = right.trigger;
    value_[static_cast<int>(Button::LeftGrip)] = left.squeeze;
    value_[static_cast<int>(Button::RightGrip)] = right.squeeze;
    value_[static_cast<int>(Button::X)] = b(left.primary);
    value_[static_cast<int>(Button::Y)] = b(left.secondary);
    value_[static_cast<int>(Button::A)] = b(right.primary);
    value_[static_cast<int>(Button::B)] = b(right.secondary);
    value_[static_cast<int>(Button::LeftStick)] = b(left.stickClick);
    value_[static_cast<int>(Button::RightStick)] = b(right.stickClick);

    bool pressedNow[kButtons] = {};
    for (int i = 0; i < kButtons; ++i)
    {
        if (!down_[i] && value_[i] >= kPress)
        {
            down_[i] = true;
            pressedNow[i] = true;
        }
        else if (down_[i] && value_[i] <= kRelease)
        {
            down_[i] = false;
        }
    }

    std::vector<ButtonPress> presses;
    for (const auto &binding : bindings_)
    {
        if (pressedNow[static_cast<int>(binding.button)])
            presses.push_back({binding.action, HandOf(binding.button)});
    }
    return presses;
}

float XRControls::Value(Action action) const
{
    return std::max(HandValue(action, 0), HandValue(action, 1));
}

float XRControls::HandValue(Action action, unsigned int hand) const
{
    float value = 0.0f;
    for (const auto &binding : bindings_)
    {
        if (binding.action == action && HandOf(binding.button) == hand)
            value = std::max(value, value_[static_cast<int>(binding.button)]);
    }
    return value;
}

XRInput::HandState XRControls::Remap(const XRInput::HandState &raw,
                                     unsigned int hand) const
{
    XRInput::HandState mapped = raw;
    mapped.triggerActive = true;
    mapped.trigger = HandValue(Action::Select, hand);
    mapped.squeezeActive = true;
    mapped.squeeze = HandValue(Action::Grab, hand);
    return mapped;
}
