#include "QuestCalibration.hh"
#include "XRPoseConverter.hh"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace
{
constexpr double PI = 3.14159265358979323846;

std::string JsonNumber(
    double d)
{
    if (!std::isfinite(d))
    {
        return "null";
    }
    std::ostringstream s;
    s << std::setprecision(12) << d;
    return s.str();
}

std::string JsonString(
    const std::string &s)
{
    std::ostringstream o;
    o << '"';
    for (unsigned char c : s)
    {
        if (c == '"')
        {
            o << "\\\"";
        }
        else if (c == '\\')
        {
            o << "\\\\";
        }
        else if (c == '\n')
        {
            o << "\\n";
        }
        else if (c < 0x20)
        {
            o << "\\u" << std::hex << std::setfill('0') << std::setw(4)
              << int(c) << std::dec;
        }
        else
        {
            o << char(c);
        }
    }
    o << '"';
    return o.str();
}
}  // namespace

void QuestCalibration::Accumulator::Add(
    const XRPose3 &pose)
{
    const auto &p = pose.pos;
    sum += p;
    sumSquares += XRVec3(p.x * p.x, p.y * p.y, p.z * p.z);

    const auto &q = pose.rot;
    if (count == 0)
    {
        reference = q;
    }
    double w = q.w, x = q.x, y = q.y, z = q.z;
    if (reference.w * w + reference.x * x + reference.y * y +
        reference.z * z < 0)
    {
        w = -w;
        x = -x;
        y = -y;
        z = -z;
    }
    qw += w;
    qx += x;
    qy += y;
    qz += z;
    ++count;
}

XRPose3 QuestCalibration::Accumulator::Mean() const
{
    if (count == 0)
    {
        return {};
    }
    const auto pos = sum / double(count);
    XRQuat q(qw, qx, qy, qz);
    q.Normalize();
    return {pos, q};
}

double QuestCalibration::Accumulator::PosStdDev() const
{
    if (count == 0)
    {
        return 0;
    }
    const auto avg = sum / double(count);
    const auto sq = sumSquares / double(count);
    const double variance =
        std::max(0.0, sq.x - avg.x * avg.x) +
        std::max(0.0, sq.y - avg.y * avg.y) +
        std::max(0.0, sq.z - avg.z * avg.z);
    return std::sqrt(variance);
}

double QuestCalibration::Accumulator::OrientationDispersion() const
{
    if (count == 0)
    {
        return 0;
    }
    const double length =
        std::sqrt(qw * qw + qx * qx + qy * qy + qz * qz) / double(count);
    return 2.0 * std::acos(std::clamp(length, 0.0, 1.0));
}

std::vector<QuestCalibration::Step> QuestCalibration::MakeSteps(
    Mode mode)
{
    std::vector<Step> out;
    auto put = [&](bool rot, int axis, double value, const std::string &label,
                   int seconds = 10)
    {
        out.push_back({rot, axis, value, seconds, label});
    };

    if (mode != Mode::Position)
    {
        put(true, 2, 0, "Neutral pose: look straight ahead and remain still");
        put(true, 2, -PI / 2, "Yaw RIGHT -90 degrees; then hold still");
        put(true, 2, 0, "Return to neutral orientation; hold still");
        put(true, 2, PI / 2, "Yaw LEFT +90 degrees; then hold still");
        put(true, 1, 0, "Return to neutral orientation; hold still");
        put(true, 1, -PI / 2, "Pitch UP -90 degrees; then hold still");
        put(true, 1, 0, "Return to neutral orientation; hold still");
        put(true, 1, PI / 2, "Pitch DOWN +90 degrees; then hold still");
        put(true, 0, 0, "Return to neutral orientation; hold still");
        put(true, 0, -PI / 2, "Roll LEFT -90 degrees in FLU; hold still");
        put(true, 0, 0, "Return to neutral orientation; hold still");
        put(true, 0, PI / 2, "Roll RIGHT +90 degrees in FLU; hold still");
    }
    if (mode != Mode::Rotation)
    {
        put(false, 0, 0, "Position neutral: stand safely, look straight; hold still");
        put(false, 0, 0.2, "Move FORWARD +X 0.2 metre, if safe; hold still");
        put(false, 0, 0, "Return to starting position; hold still", 5);
        put(false, 0, -0.2, "Move BACKWARD -X 0.2 metre, if safe; hold still");
        put(false, 1, 0, "Return to starting position; hold still");
        put(false, 1, 0.2, "Move LEFT +Y 0.2 metre, if safe; hold still");
        put(false, 1, 0, "Return to starting position; hold still", 5);
        put(false, 1, -0.2, "Move RIGHT -Y 0.2 metre, if safe; hold still");
        put(false, 2, 0, "Return to starting position; hold still");
        put(false, 2, 0.2, "Move UP +Z 0.2 metre ONLY if safely possible; hold still");
        put(false, 2, 0, "Return to starting position; hold still", 5);
        put(false, 2, -0.2, "Move DOWN -Z 0.2 metre ONLY if safely possible; hold still");
    }
    return out;
}

void QuestCalibration::StartLocked(
    Mode mode)
{
    mode_ = mode;
    steps_ = MakeSteps(mode);
    results_.clear();
    rejectedAttempts_.clear();
    validationCompleted_ = false;
    results_.reserve(steps_.size());
    index_ = 0;
    seconds_ = 0;
    accumulator_ = {};
    resultPath_.clear();
    stage_ = Stage::Instruction;
    resultPath_ = SaveLocked(false);
    std::cout << "[QuestCalibration] START: " << steps_.size()
              << " states; follow each state's hold time. Move BEFORE pressing Ready.\n";
    if (!resultPath_.empty())
    {
        std::cout << "[QuestCalibration] Partial report: " << resultPath_
                  << std::endl;
    }
    AnnounceLocked();
}

void QuestCalibration::calibirateQuest()
{
    std::lock_guard<std::mutex> l(mutex_);
    StartLocked(Mode::All);
}

void QuestCalibration::calibirateRollPitchYaw()
{
    std::lock_guard<std::mutex> l(mutex_);
    StartLocked(Mode::Rotation);
}

void QuestCalibration::calibiratePosition()
{
    std::lock_guard<std::mutex> l(mutex_);
    StartLocked(Mode::Position);
}

void QuestCalibration::AnnounceLocked()
{
    if (index_ >= steps_.size())
    {
        return;
    }
    const auto &s = steps_[index_];
    instruction_ = "State " + std::to_string(index_ + 1) + "/" +
        std::to_string(steps_.size()) + " | " +
        (s.rotation ? "Rotation" : "Position") + ": " + s.label +
        ". Press READY only after reaching the pose. Hold for " +
        std::to_string(s.durationSeconds) + " seconds.";
    std::cout << "[QuestCalibration] NEXT: " << instruction_ << std::endl;
}

void QuestCalibration::ReadyForState()
{
    std::lock_guard<std::mutex> l(mutex_);
    if (stage_ != Stage::Instruction)
    {
        return;
    }
    accumulator_ = {};
    seconds_ = 0;
    began_ = Clock::now();
    stage_ = Stage::Recording;
    std::cout << "[QuestCalibration] COUNT UP state " << index_ + 1 << ": 0/"
              << steps_[index_].durationSeconds << " seconds\n";
}

void QuestCalibration::Cancel()
{
    std::lock_guard<std::mutex> l(mutex_);
    stage_ = Stage::Cancelled;
    instruction_ = "Calibration cancelled; no data applied";
    resultPath_ = SaveLocked(false);
    std::cout << "[QuestCalibration] Cancelled\n";
}

void QuestCalibration::AddOpenXRPose(
    const XrPosef &pose)
{
    // Caller supplies a pose only when xrLocateViews viewState validity bits pass.
    const auto converted = XRPoseConverter::Convert(pose);
    std::lock_guard<std::mutex> l(mutex_);
    if (stage_ == Stage::Recording)
    {
        accumulator_.Add(converted);
    }
}

void QuestCalibration::Tick()
{
    std::lock_guard<std::mutex> l(mutex_);
    if (stage_ != Stage::Recording)
    {
        return;
    }
    const int elapsed = int(std::chrono::duration_cast<std::chrono::seconds>(
        Clock::now() - began_).count());
    const int duration = steps_[index_].durationSeconds;
    const int count = std::clamp(elapsed, 0, duration);
    if (count != seconds_)
    {
        seconds_ = count;
        std::cout << "[QuestCalibration] COUNT UP state " << index_ + 1
                  << ": " << seconds_ << "/" << duration << " seconds"
                  << " | samples=" << accumulator_.count << std::endl;
    }
    if (seconds_ >= duration)
    {
        CompleteHoldLocked();
    }
}

void QuestCalibration::CompleteHoldLocked()
{
    Result r;
    r.step = steps_[index_];
    r.stateNumber = int(index_ + 1);
    r.samples = accumulator_.count;
    r.captured = r.samples >= kMinSamples;
    r.stabilityMeters = accumulator_.PosStdDev();
    r.orientationSpreadRadians = accumulator_.OrientationDispersion();
    if (r.captured)
    {
        r.pose = accumulator_.Mean();
    }

    const double maxPositionVariation = 0.15;
    if (!r.captured || r.stabilityMeters > maxPositionVariation ||
        r.orientationSpreadRadians > 0.20)
    {
        std::cout << "[QuestCalibration] HOLD REJECTED: insufficient tracking or "
                     "movement (" << r.samples << " samples, deviation="
                  << r.stabilityMeters << " m, angular spread="
                  << r.orientationSpreadRadians << " rad). Retry.\n";
        rejectedAttempts_.push_back(r);
        resultPath_ = SaveLocked(false);
        std::ostringstream reason;
        reason << "Hold rejected (" << r.samples << " samples, position variation "
               << std::fixed << std::setprecision(3) << r.stabilityMeters
               << " m, rotation variation " << r.orientationSpreadRadians
               << " rad). Check tracking, stand still, then press READY to retry this state.";
        instruction_ = reason.str();
        stage_ = Stage::Instruction;
        accumulator_ = {};
        seconds_ = 0;
        return;
    }

    results_.push_back(r);
    resultPath_ = SaveLocked(false);
    std::cout << "[QuestCalibration] COMPLETE state " << index_ + 1 << "/"
              << steps_.size() << " (" << r.samples << " samples)\n";
    ++index_;
    seconds_ = 0;
    accumulator_ = {};
    if (index_ < steps_.size())
    {
        stage_ = Stage::Instruction;
        AnnounceLocked();
    }
    else
    {
        FinishLocked();
    }
}

bool QuestCalibration::ValidateLocked()
{
    if (results_.size() != steps_.size())
    {
        return false;
    }
    bool pass = true;
    for (std::size_t i = 0; i < results_.size(); ++i)
    {
        auto &r = results_[i];
        if (r.step.target == 0)
        {
            r.valid = r.captured;
            // The 2nd and subsequent neutral holds must return near the first
            // neutral pose of the current phase, rather than simply be stable.
            const std::size_t phaseStart =
                (mode_ == Mode::All && !r.step.rotation) ? 12 : 0;
            if (i > phaseStart)
            {
                const auto &baseline = results_[phaseStart].pose;
                const auto rel = baseline.rot.Inverse() * r.pose.rot;
                const double angle =
                    2.0 * std::acos(std::clamp(std::abs(rel.w), 0.0, 1.0));
                if (r.step.rotation)
                {
                    // Rotation calibration does not constrain head translation.
                    r.valid = angle < 25.0 * PI / 180.0;
                }
                else
                {
                    const auto distance = (r.pose.pos - baseline.pos).Length();
                    r.valid = distance < 0.10 && angle < 25.0 * PI / 180.0;
                }
            }
            if (!r.valid)
            {
                pass = false;
            }
            continue;
        }

        if (i == 0 || !results_[i - 1].captured)
        {
            r.valid = false;
            pass = false;
            continue;
        }

        const auto &neutral = results_[i - 1].pose;
        const auto &motion = r.pose;
        XRVec3 delta;
        if (r.step.rotation)
        {
            auto relative = neutral.rot.Inverse() * motion.rot;
            delta = relative.Euler();
        }
        else
        {
            delta = neutral.rot.Inverse().RotateVector(motion.pos - neutral.pos);
        }
        r.observed = delta;

        if (r.step.rotation)
        {
            // Compare quaternions directly: Euler components become ambiguous
            // near +/-90 degree pitch and can report artificial roll/yaw flips.
            const double halfTarget = 0.5 * r.step.target;
            const double sine = std::sin(halfTarget);
            const double ex = r.step.axis == 0 ? sine : 0.0;
            const double ey = r.step.axis == 1 ? sine : 0.0;
            const double ez = r.step.axis == 2 ? sine : 0.0;
            const XRQuat expected(std::cos(halfTarget), ex, ey, ez);
            const auto relative = neutral.rot.Inverse() * motion.rot;
            const double dot = std::abs(expected.Dot(relative));
            r.orientationErrorRadians = 2.0 * std::acos(std::clamp(dot, 0.0, 1.0));
            r.valid = r.orientationErrorRadians <= 0.35 * std::abs(r.step.target);
            std::cout << "[QuestCalibration] State " << i + 1
                      << " orientation error=" << r.orientationErrorRadians
                      << " rad => " << (r.valid ? "OK" : "FAILED") << std::endl;
        }
        else
        {
            const double axis = (r.step.axis == 0 ? delta.x
                : r.step.axis == 1 ? delta.y
                                    : delta.z);
            const double side = (r.step.axis == 0
                ? std::max(std::abs(delta.y), std::abs(delta.z))
                : r.step.axis == 1
                    ? std::max(std::abs(delta.x), std::abs(delta.z))
                    : std::max(std::abs(delta.x), std::abs(delta.y)));
            // Position holds require the expected direction, at least 65% of
            // target distance, and clear dominance over the other axes.
            const double minimum = std::abs(r.step.target) * 0.65;
            r.valid = (axis * r.step.target > 0 && std::abs(axis) > minimum &&
                std::abs(axis) > side * 1.2);
            std::cout << "[QuestCalibration] State " << i + 1
                      << " observed axis=" << axis << " m expected sign="
                      << (r.step.target > 0 ? "+" : "-") << " => "
                      << (r.valid ? "OK" : "FAILED") << std::endl;
        }
        if (!r.valid)
        {
            pass = false;
        }
    }
    return pass;
}

void QuestCalibration::FinishLocked()
{
    const bool success = ValidateLocked();
    validationCompleted_ = true;
    stage_ = success ? Stage::Success : Stage::Failed;
    instruction_ = success
        ? "Calibration PASSED. Verify saved report before applying camera pose."
        : "Calibration FAILED. Check sign conventions and motion directions; do not apply to camera.";
    resultPath_ = SaveLocked(success);
    if (resultPath_.empty())
    {
        stage_ = Stage::Failed;
        instruction_ = "Calibration completed but saving failed. No data applied.";
    }
    std::cout << "[QuestCalibration] "
              << (stage_ == Stage::Success ? "SUCCESS" : "FAILED")
              << " | file=" << resultPath_ << std::endl;
}

std::string QuestCalibration::SaveLocked(
    bool success) const
{
    namespace fs = std::filesystem;
    try
    {
        const char *xdg = std::getenv("XDG_CONFIG_HOME");
        const char *home = std::getenv("HOME");
        if ((!xdg || !*xdg) && (!home || !*home))
        {
            return {};
        }
        const fs::path config = (xdg && *xdg) ? fs::path(xdg) : fs::path(home) / ".config";
        const fs::path dir = config / "mujoco_openxr";
        fs::create_directories(dir);
        // Never overwrite the last PASSED calibration with a failed attempt.
        const fs::path destination =
            dir / (success ? "quest_calibration.json" : "quest_calibration_last_attempt.json");
        const fs::path temp =
            dir / (success ? "quest_calibration.json.tmp" : "quest_calibration_last_attempt.json.tmp");
        // Preserve the previous attempt when a new run starts writing its empty checkpoint.
        if (!success && resultPath_.empty() && results_.empty() &&
            rejectedAttempts_.empty() && fs::exists(destination))
        {
            fs::copy_file(destination, dir / "quest_calibration_last_attempt.json.bak",
                fs::copy_options::overwrite_existing);
        }

        std::ofstream out(temp, std::ios::trunc);
        if (!out)
        {
            return {};
        }
        std::time_t now = std::time(nullptr);
        out << "{\n  \"schema_version\": 1,\n  \"reference_space\": \"LOCAL\",\n"
            << "  \"coordinate_system\": \"FLU\",\n  \"session_time_unix\": " << now << ",\n"
            << "  \"default_hold_seconds\": 10,\n  \"passed\": " << (success ? "true" : "false") << ",\n"
            << "  \"auto_apply\": false,\n  \"total_states\": " << steps_.size() << ",\n"
            << "  \"completed_states\": " << results_.size() << ",\n"
            << "  \"validation_completed\": " << (validationCompleted_ ? "true" : "false") << ",\n"
            << "  \"rejected_hold_attempts\": " << rejectedAttempts_.size() << ",\n"
            << "  \"states\": [\n";
        for (std::size_t i = 0; i < results_.size(); ++i)
        {
            const auto &r = results_[i];
            const auto &p = r.pose.pos;
            const auto &q = r.pose.rot;
            out << "    {\"index\": " << r.stateNumber << ", \"phase\": "
                << JsonString(r.step.rotation ? "rotation" : "position")
                << ", \"instruction\": " << JsonString(r.step.label)
                << ", \"hold_seconds\": " << r.step.durationSeconds
                << ", \"axis\": " << r.step.axis << ", \"target\": " << JsonNumber(r.step.target)
                << ", \"samples\": " << r.samples << ", \"stability_m\": " << JsonNumber(r.stabilityMeters)
                << ", \"orientation_spread_rad\": " << JsonNumber(r.orientationSpreadRadians)
                << ", \"orientation_error_rad\": " << JsonNumber(r.orientationErrorRadians)
                << ", \"captured\": " << (r.captured ? "true" : "false")
                << ", \"passed\": " << (validationCompleted_ ? (r.valid ? "true" : "false") : "null")
                << ", \"position_flu\": [" << JsonNumber(p.x) << "," << JsonNumber(p.y) << "," << JsonNumber(p.z) << "]"
                << ", \"quaternion_wxyz\": [" << JsonNumber(q.w) << "," << JsonNumber(q.x) << "," << JsonNumber(q.y) << "," << JsonNumber(q.z) << "]"
                << ", \"observed_rpy_or_xyz\": [" << JsonNumber(r.observed.x) << "," << JsonNumber(r.observed.y) << "," << JsonNumber(r.observed.z) << "]}"
                << (i + 1 == results_.size() ? "\n" : ",\n");
        }
        out << "  ],\n  \"rejected_attempts\": [\n";
        for (std::size_t i = 0; i < rejectedAttempts_.size(); ++i)
        {
            const auto &r = rejectedAttempts_[i];
            out << "    {\"state\": " << r.stateNumber
                << ", \"phase\": " << JsonString(r.step.rotation ? "rotation" : "position")
                << ", \"instruction\": " << JsonString(r.step.label)
                << ", \"hold_seconds\": " << r.step.durationSeconds
                << ", \"samples\": " << r.samples
                << ", \"stability_m\": " << JsonNumber(r.stabilityMeters)
                << ", \"orientation_spread_rad\": " << JsonNumber(r.orientationSpreadRadians)
                << ", \"captured\": " << (r.captured ? "true" : "false") << "}"
                << (i + 1 == rejectedAttempts_.size() ? "\n" : ",\n");
        }
        out << "  ]\n}\n";
        out.flush();
        if (!out)
        {
            return {};
        }
        out.close();
        if (success && fs::exists(destination))
        {
            fs::copy_file(destination, dir / "quest_calibration.json.bak",
                fs::copy_options::overwrite_existing);
        }
        fs::rename(temp, destination);
        return destination.string();
    }
    catch (const std::exception &ex)
    {
        std::cerr << "[QuestCalibration] Save failed: " << ex.what() << std::endl;
        return {};
    }
}

QuestCalibration::Snapshot QuestCalibration::GetSnapshot() const
{
    std::lock_guard<std::mutex> l(mutex_);
    Snapshot s;
    s.instruction = instruction_;
    s.seconds = seconds_;
    s.samples = accumulator_.count;
    s.state = steps_.empty() ? 0 : int(std::min(index_ + 1, steps_.size()));
    s.total = int(steps_.size());
    s.duration = index_ < steps_.size() ? steps_[index_].durationSeconds : 10;
    s.phase = (index_ < steps_.size() ? (steps_[index_].rotation ? "Rotation" : "Position") : "Completed");
    s.phaseState = (index_ < steps_.size() ? int(index_ % 12) + 1 : 12);
    s.resultPath = resultPath_;
    switch (stage_)
    {
        case Stage::Idle: s.status = "idle"; break;
        case Stage::Instruction: s.status = "instruction"; break;
        case Stage::Recording: s.status = "recording"; break;
        case Stage::Success: s.status = "success"; break;
        case Stage::Failed: s.status = "failed"; break;
        case Stage::Cancelled: s.status = "cancelled"; break;
    }
    return s;
}
