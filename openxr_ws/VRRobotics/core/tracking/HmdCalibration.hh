#pragma once

#include <gz/math/Pose3.hh>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

namespace vr::core
{
// Thread-safe head-mounted display calibration (formerly QuestCalibration).
// The UI thread calls Start/Ready/Tick/Snapshot and does every file write; the
// render thread only calls AddPose with tracked head poses (tracking space,
// Gazebo FLU axes). This is the one core class that is used from two threads,
// so it keeps its own mutex.
class HmdCalibration
{
public:
    struct Snapshot
    {
        std::string instruction;
        std::string status; // idle, instruction, recording, success, failed, cancelled
        std::string phase;
        int state = 0;       // current state: 1..24
        int phaseState = 0;  // state within phase: 1..12
        int total = 24;
        int seconds = 0;     // count-UP: 0..30
        int duration = 10;
        int samples = 0;
        std::string resultPath;
    };

    void calibirateQuest();
    void calibirateRollPitchYaw(); // starts only the 12 orientation states
    void calibiratePosition();     // starts only the 12 translation states
    void ReadyForState();          // UI confirmation: start the current state's hold
    void Cancel();
    void AddPose(const gz::math::Pose3d &pose);
    // Where reports are written (platform config dir + "/gazebo_openxr").
    void SetReportDirectory(const std::string &directory);
    void Tick();
    Snapshot GetSnapshot() const;

private:
    using Clock = std::chrono::steady_clock;
    enum class Stage { Idle, Instruction, Recording, Success, Failed, Cancelled };
    enum class Mode { All, Rotation, Position };
    struct Step
    {
        bool rotation;
        int axis;              // 0=roll/X, 1=pitch/Y, 2=yaw/Z (rotation)
                               // 0=X, 1=Y, 2=Z (translation)
        double target;         // target radians or meters; neutral=0
        int durationSeconds;
        std::string label;
    };
    struct Accumulator
    {
        int count = 0;
        gz::math::Vector3d sum{0,0,0};
        gz::math::Vector3d sumSquares{0,0,0};
        gz::math::Quaterniond reference{1,0,0,0};
        double qw=0,qx=0,qy=0,qz=0;
        void Add(const gz::math::Pose3d &pose);
        gz::math::Pose3d Mean() const;
        double PosStdDev() const;
        double OrientationDispersion() const;
    };
    struct Result
    {
        Step step;
        int stateNumber = 0;
        bool captured = false;
        bool valid = false;
        int samples = 0;
        double stabilityMeters = 0;
        double orientationSpreadRadians = 0;
        double orientationErrorRadians = 0;
        gz::math::Pose3d pose;
        gz::math::Vector3d observed{0,0,0};
    };

    mutable std::mutex mutex_;
    std::vector<Step> steps_;
    std::vector<Result> results_;
    std::vector<Result> rejectedAttempts_;
    Mode mode_ = Mode::All;
    Stage stage_ = Stage::Idle;
    bool validationCompleted_ = false;
    std::size_t index_ = 0;
    Clock::time_point began_{};
    Accumulator accumulator_;
    std::string instruction_ = "Press Auto Calibration to start";
    std::string resultPath_;
    std::string reportDirectory_;
    int seconds_ = 0;
    static constexpr int kMinSamples = 30;

    void StartLocked(Mode mode);
    void AnnounceLocked();
    void CompleteHoldLocked();
    void FinishLocked();
    bool ValidateLocked();
    std::string SaveLocked(bool success) const;
    static std::vector<Step> MakeSteps(Mode mode);
};
}
