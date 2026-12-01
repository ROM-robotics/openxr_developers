#pragma once

#include <openxr/openxr.h>

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

#include "XRMath.hh"

// gz-harmonic ၏ QuestCalibration ကို gz-math/Qt dependency မပါဘဲ ပြန်ရေးထားသည်
// (logic/algorithm/timing/JSON schema အားလုံး မပြောင်းလဲဘဲ)။ Thread-safe
// calibration engine ဖြစ်သည် — main render thread က Start/Ready/Tick/Snapshot
// ကိုခေါ်ပြီး OpenXR render thread က xrLocateViews validity check ပြီးမှ
// AddOpenXRPose ကို ခေါ်သည်။
class QuestCalibration
{
public:
    struct Snapshot
    {
        std::string instruction;
        std::string status;  // idle, instruction, recording, success, failed, cancelled
        std::string phase;
        int state = 0;        // current state: 1..24
        int phaseState = 0;   // state within phase: 1..12
        int total = 24;
        int seconds = 0;      // count-UP: 0..30
        int duration = 10;
        int samples = 0;
        std::string resultPath;
    };

    void calibirateQuest();
    void calibirateRollPitchYaw();  // starts only the 12 orientation states
    void calibiratePosition();      // starts only the 12 translation states
    void ReadyForState();           // UI confirmation: start the current state's hold
    void Cancel();
    void AddOpenXRPose(const XrPosef &pose);
    void Tick();
    Snapshot GetSnapshot() const;

private:
    using Clock = std::chrono::steady_clock;
    enum class Stage { Idle, Instruction, Recording, Success, Failed, Cancelled };
    enum class Mode { All, Rotation, Position };

    struct Step
    {
        bool rotation;
        int axis;        // 0=roll/X, 1=pitch/Y, 2=yaw/Z (rotation)
                         // 0=X, 1=Y, 2=Z (translation)
        double target;    // target radians or meters; neutral=0
        int durationSeconds;
        std::string label;
    };

    struct Accumulator
    {
        int count = 0;
        XRVec3 sum{0, 0, 0};
        XRVec3 sumSquares{0, 0, 0};
        XRQuat reference{1, 0, 0, 0};
        double qw = 0, qx = 0, qy = 0, qz = 0;

        void Add(const XRPose3 &pose);
        XRPose3 Mean() const;
        double PosStdDev() const;
        double OrientationDispersion() const;
    };

    struct Result
    {
        Step step{};
        int stateNumber = 0;
        bool captured = false;
        bool valid = false;
        int samples = 0;
        double stabilityMeters = 0;
        double orientationSpreadRadians = 0;
        double orientationErrorRadians = 0;
        XRPose3 pose{};
        XRVec3 observed{0, 0, 0};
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
