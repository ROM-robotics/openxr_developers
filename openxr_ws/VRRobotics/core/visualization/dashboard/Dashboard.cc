#include "core/visualization/dashboard/Dashboard.hh"

#include <chrono>
#include <iostream>

namespace vr::core
{
Dashboard::Dashboard(std::unique_ptr<RobotTelemetrySource> robot,
                     std::unique_ptr<ISystemTelemetry> system)
    : robot_(robot ? std::move(robot)
                   : std::make_unique<SampleRobotTelemetrySource>()),
      system_(std::move(system))
{
}

Dashboard::~Dashboard()
{
    Stop();
}

void Dashboard::Start()
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (running_)
        return;
    // Painting text in a worker thread is only safe once the font database
    // has been created on the GUI thread, so paint one image here first.
    latest_ = renderer_.Render(DashboardData{});
    fresh_ = false;
    running_ = true;
    thread_ = std::thread([this] { Loop(); });
    std::cout << "[XRDashboard] Started with the '" << robot_->Name()
              << "' robot source" << std::endl;
}

void Dashboard::Stop()
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        running_ = false;
    }
    wake_.notify_all();
    if (thread_.joinable())
        thread_.join();
}

void Dashboard::SetActive(bool active)
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (active_ == active)
            return;
        active_ = active;
    }
    wake_.notify_all();
}

void Dashboard::SetFrameStats(double fps, double frameTimeMs, double budgetMs)
{
    std::lock_guard<std::mutex> lock(mutex_);
    stats_.fps = fps;
    stats_.frameTimeMs = frameTimeMs;
    stats_.budgetMs = budgetMs;
}

void Dashboard::SetMode(const std::string &mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mode_ = mode;
}

bool Dashboard::TakeImage(QImage &image)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!fresh_)
        return false;
    image = latest_;
    fresh_ = false;
    return true;
}

void Dashboard::Loop()
{
    using Clock = std::chrono::steady_clock;
    const auto start = Clock::now();
    auto lastSystemSample = start - std::chrono::seconds(10);
    SystemState system;
    constexpr auto kInterval = std::chrono::milliseconds(250);

    std::unique_lock<std::mutex> lock(mutex_);
    while (running_)
    {
        wake_.wait_for(lock, kInterval, [this] { return !running_; });
        if (!running_)
            break;
        if (!active_)
            continue;

        const auto now = Clock::now();
        const double t = std::chrono::duration<double>(now - start).count();
        const SystemState vr = stats_;
        const std::string mode = mode_;
        lock.unlock();

        // CPU and GPU change slowly; sampling once a second is enough.
        if (system_ && now - lastSystemSample >= std::chrono::seconds(1))
        {
            system_->Sample(system);
            lastSystemSample = now;
        }
        system.fps = vr.fps;
        system.frameTimeMs = vr.frameTimeMs;
        system.budgetMs = vr.budgetMs;
        system.networkLatencyMs = latency_.LatencyMs(t);

        DashboardData data;
        data.timeSeconds = t;
        data.robot = robot_->Read(t);
        data.system = system;
        data.interactionMode = mode;
        QImage image = renderer_.Render(data);

        lock.lock();
        latest_ = std::move(image);
        fresh_ = true;
    }
}
}
