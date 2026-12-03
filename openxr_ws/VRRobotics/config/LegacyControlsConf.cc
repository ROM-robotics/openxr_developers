#include "config/LegacyControlsConf.hh"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace vr::config::LegacyControlsConf
{
namespace
{
using core::Action;
using L = core::LogicalInput;

struct ActionName
{
    const char *name;
    Action action;
};
constexpr ActionName kActions[] = {
    {"Select", Action::Select}, {"Grab", Action::Grab},
    {"Sprint", Action::Sprint}, {"Pause", Action::Pause},
    {"Recenter", Action::Recenter}, {"ResetWorld", Action::ResetWorld},
    {"CycleDashboard", Action::CycleDashboard}};

struct ButtonName
{
    const char *name;
    L input;
};
constexpr ButtonName kButtons[] = {
    {"LeftTrigger", L::TriggerLeft}, {"RightTrigger", L::TriggerRight},
    {"LeftGrip", L::GripLeft},       {"RightGrip", L::GripRight},
    {"X", L::PrimaryLeft},           {"Y", L::SecondaryLeft},
    {"A", L::PrimaryRight},          {"B", L::SecondaryRight},
    {"LeftStick", L::StickClickLeft}, {"RightStick", L::StickClickRight}};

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
}

std::vector<Entry> Defaults()
{
    return {
        {Action::Select, L::TriggerRight},
        {Action::Grab, L::GripLeft},
        {Action::Grab, L::GripRight},
        {Action::Sprint, L::TriggerLeft},
        {Action::Pause, L::PrimaryRight},
        {Action::Recenter, L::SecondaryRight},
        {Action::CycleDashboard, L::PrimaryLeft},
        {Action::ResetWorld, L::SecondaryLeft},
    };
}

std::vector<Entry> Parse(const std::string &text,
                         std::vector<std::string> &errors)
{
    std::vector<Entry> result;
    std::vector<Action> mentioned;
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
        const auto actionName =
            equals == std::string::npos ? "" : Lower(Trim(line.substr(0, equals)));
        const auto *action = std::find_if(
            std::begin(kActions), std::end(kActions),
            [&](const ActionName &a) { return Lower(a.name) == actionName; });
        if (action == std::end(kActions))
        {
            errors.push_back("line " + std::to_string(number) +
                             ": unknown action in '" + line + "'");
            continue;
        }

        std::vector<Entry> buttons;
        bool ok = true;
        std::istringstream list(line.substr(equals + 1));
        std::string word;
        while (std::getline(list, word, ','))
        {
            word = Lower(Trim(word));
            if (word == "none")
                continue;
            const auto *button = std::find_if(
                std::begin(kButtons), std::end(kButtons),
                [&](const ButtonName &b) { return Lower(b.name) == word; });
            if (button == std::end(kButtons))
            {
                errors.push_back("line " + std::to_string(number) +
                                 ": unknown button '" + Trim(word) + "'");
                ok = false;
                break;
            }
            buttons.push_back({action->action, button->input});
        }
        if (!ok)
            continue;
        // A later line for the same action replaces an earlier one.
        result.erase(std::remove_if(result.begin(), result.end(),
                                    [&](const Entry &e)
                                    { return e.action == action->action; }),
                     result.end());
        result.insert(result.end(), buttons.begin(), buttons.end());
        mentioned.push_back(action->action);
    }

    for (const auto &entry : Defaults())
    {
        if (std::find(mentioned.begin(), mentioned.end(), entry.action) ==
            mentioned.end())
            result.push_back(entry);
    }
    return result;
}

core::BindingSet ToBindingSet(const std::vector<Entry> &entries)
{
    core::BindingSet set;
    set.defaultMode = core::InteractionMode::Navigate;
    set.global = {{L::StickLeft, Action::Walk}, {L::StickRight, Action::Turn}};
    auto &navigate = set.modes[core::InteractionMode::Navigate];
    navigate.clear();
    for (const auto &entry : entries)
        navigate.push_back({entry.input, entry.action});
    return set;
}
}
