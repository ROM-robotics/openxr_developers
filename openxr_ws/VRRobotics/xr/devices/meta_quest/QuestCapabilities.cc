#include "xr/devices/meta_quest/QuestCapabilities.hh"

#include <algorithm>
#include <cctype>

namespace vr::xr::quest
{
std::string DetectModel(const std::string &systemName)
{
    std::string name = systemName;
    std::transform(name.begin(), name.end(), name.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    if (name.find("quest") == std::string::npos)
        return {};
    // Most specific first: "quest 3s" also contains "quest 3".
    if (name.find("quest 3s") != std::string::npos)
        return "meta_quest_3s";
    if (name.find("quest 3") != std::string::npos)
        return "meta_quest_3";
    if (name.find("quest pro") != std::string::npos)
        return "meta_quest_pro";
    if (name.find("quest 2") != std::string::npos)
        return "meta_quest_2";
    return "meta_quest";
}
}
