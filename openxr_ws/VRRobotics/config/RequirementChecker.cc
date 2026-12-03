#include "config/RequirementChecker.hh"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <sstream>

namespace vr::config
{
namespace
{
std::vector<long> Parts(const std::string &version)
{
    std::vector<long> parts;
    std::stringstream stream(version);
    std::string item;
    while (std::getline(stream, item, '.'))
    {
        try
        {
            parts.push_back(std::stol(item));
        }
        catch (...)
        {
            parts.push_back(0);
        }
    }
    return parts;
}

long Major(const std::string &version)
{
    const auto parts = Parts(version);
    return parts.empty() ? -1 : parts.front();
}

std::string Lower(std::string text)
{
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return text;
}

using Status = RequirementChecker::Result::Status;
}

bool RequirementChecker::VersionAtLeast(const std::string &actual,
                                        const std::string &minimum)
{
    auto a = Parts(actual);
    auto m = Parts(minimum);
    const auto size = std::max(a.size(), m.size());
    a.resize(size, 0);
    m.resize(size, 0);
    return !std::lexicographical_compare(a.begin(), a.end(), m.begin(), m.end());
}

std::vector<RequirementChecker::Result> RequirementChecker::Run(
    const Requirements &r, const SystemFacts &f)
{
    std::vector<Result> out;
    if (!r.loaded)
    {
        out.push_back({"requirements", Status::Skipped,
                       "no requirements file for this OS"});
        return out;
    }
    const auto add = [&](const std::string &name, bool required, bool ok,
                         const std::string &detail)
    {
        if (required)
            out.push_back({name, ok ? Status::Pass : Status::Fail, detail});
    };

    add("os.name", !r.osName.empty(), Lower(f.osId) == Lower(r.osName),
        "want " + r.osName + ", have " + (f.osId.empty() ? "?" : f.osId));
    add("os.min_version", !r.osMinVersion.empty(),
        !f.osVersion.empty() && VersionAtLeast(f.osVersion, r.osMinVersion),
        "want >= " + r.osMinVersion + ", have " +
            (f.osVersion.empty() ? "?" : f.osVersion));
    add("openxr.loader_min_version", !r.loaderMinVersion.empty(),
        VersionAtLeast(f.openxrLoader, r.loaderMinVersion),
        "want >= " + r.loaderMinVersion + ", have " + f.openxrLoader);
    add("openxr.runtime", !r.runtime.empty(),
        Lower(f.activeRuntime).find(Lower(r.runtime)) != std::string::npos,
        "want " + r.runtime + ", active " +
            (f.activeRuntime.empty() ? "none" : f.activeRuntime));
    add("simulator.gz_sim", !r.gzSim.empty(),
        Major(f.gzSim) >= 0 && Major(f.gzSim) == Major(r.gzSim),
        "want gz-sim " + r.gzSim + ", built with " + f.gzSim);
    add("gpu.vendor", !r.gpuVendor.empty(),
        Lower(f.gpuVendor) == Lower(r.gpuVendor),
        "want " + r.gpuVendor + ", have " +
            (f.gpuVendor.empty() ? "unknown" : f.gpuVendor) +
            (f.gpuDriver.empty() ? "" : " " + f.gpuDriver));
    if (r.checkFlatpakGl)
        out.push_back({"gpu.check_flatpak_gl_matches_driver", Status::Skipped,
                       "run tools/doctor.sh"});
    return out;
}

bool RequirementChecker::AllPassed(const std::vector<Result> &results)
{
    return std::none_of(results.begin(), results.end(), [](const Result &r)
                        { return r.status == Status::Fail; });
}

bool RequirementChecker::MustStop(const Requirements &requirements,
                                  const std::vector<Result> &results)
{
    return requirements.enforce == "error" && !AllPassed(results);
}

void RequirementChecker::Log(const std::vector<Result> &results)
{
    for (const auto &r : results)
    {
        const char *tag = r.status == Status::Pass ? "OK  "
            : (r.status == Status::Fail ? "FAIL" : "SKIP");
        (r.status == Status::Fail ? std::cerr : std::cout)
            << "[Requirements] " << tag << ' ' << r.name << ": " << r.detail
            << std::endl;
    }
}
}
