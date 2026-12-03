#include "xr/devices/meta_quest/QuestExtensions.hh"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>

namespace vr::xr::quest
{
void RequestDisplayRefreshRate(XrInstance instance, XrSession session,
                               float preferredHz)
{
    if (instance == XR_NULL_HANDLE || session == XR_NULL_HANDLE)
        return;
    PFN_xrEnumerateDisplayRefreshRatesFB enumerateRates = nullptr;
    PFN_xrRequestDisplayRefreshRateFB requestRate = nullptr;
    xrGetInstanceProcAddr(instance, "xrEnumerateDisplayRefreshRatesFB",
        reinterpret_cast<PFN_xrVoidFunction *>(&enumerateRates));
    xrGetInstanceProcAddr(instance, "xrRequestDisplayRefreshRateFB",
        reinterpret_cast<PFN_xrVoidFunction *>(&requestRate));
    if (!enumerateRates || !requestRate)
        return;

    uint32_t rateCount = 0;
    XrResult result = enumerateRates(session, 0, &rateCount, nullptr);
    std::vector<float> rates(rateCount);
    if (XR_SUCCEEDED(result) && rateCount > 0)
        result = enumerateRates(session, rateCount, &rateCount, rates.data());
    std::cout << "[XRRuntime] Supported display refresh rates:";
    for (const float rate : rates)
        std::cout << ' ' << rate;
    std::cout << std::endl;

    const auto match = std::find_if(rates.begin(), rates.end(),
        [preferredHz](float rate) { return std::abs(rate - preferredHz) < 0.1f; });
    if (XR_SUCCEEDED(result) && match != rates.end())
    {
        result = requestRate(session, *match);
        std::cout << "[XRRuntime] " << preferredHz << " Hz refresh request "
                  << (XR_SUCCEEDED(result) ? "accepted" : "rejected")
                  << std::endl;
    }
    else
    {
        std::cout << "[XRRuntime] Runtime does not advertise " << preferredHz
                  << " Hz; keeping its selected refresh rate" << std::endl;
    }
}

bool HandleRefreshRateEvent(const XrEventDataBuffer &event)
{
    if (event.type != XR_TYPE_EVENT_DATA_DISPLAY_REFRESH_RATE_CHANGED_FB)
        return false;
    const auto *rate =
        reinterpret_cast<const XrEventDataDisplayRefreshRateChangedFB *>(&event);
    std::cout << "[XRRuntime] Display refresh changed "
              << rate->fromDisplayRefreshRate << " -> "
              << rate->toDisplayRefreshRate << " Hz" << std::endl;
    return true;
}
}
