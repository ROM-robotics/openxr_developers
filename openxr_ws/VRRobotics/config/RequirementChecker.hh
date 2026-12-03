#pragma once

#include <string>
#include <vector>

#include "config/Settings.hh"

namespace vr::config
{
// What the machine actually has. Filled by the composition root from the
// platform backend and compile-time versions.
struct SystemFacts
{
    std::string osId;             // e.g. "ubuntu"
    std::string osVersion;        // e.g. "22.04"
    std::string openxrLoader;     // e.g. "1.0.34"
    std::string activeRuntime;    // runtime manifest path or name
    std::string gzSim;            // e.g. "8.9.0"
    std::string gpuVendor;        // e.g. "nvidia" ("" = unknown)
    std::string gpuDriver;        // e.g. "580.196.11"
};

// Compares profiles/requirements/<os>.yaml with the machine. The same file is
// read by tools/doctor.sh, so both report the same requirements.
class RequirementChecker
{
public:
    struct Result
    {
        enum class Status { Pass, Fail, Skipped };
        std::string name;
        Status status;
        std::string detail;
    };

    static std::vector<Result> Run(const Requirements &requirements,
                                   const SystemFacts &facts);
    static bool AllPassed(const std::vector<Result> &results);
    // True when a failed requirement must stop start-up (enforce: error).
    static bool MustStop(const Requirements &requirements,
                         const std::vector<Result> &results);
    static void Log(const std::vector<Result> &results);

    // Dotted version comparison: "22.04" >= "22.4" -> true.
    static bool VersionAtLeast(const std::string &actual,
                               const std::string &minimum);
};
}
