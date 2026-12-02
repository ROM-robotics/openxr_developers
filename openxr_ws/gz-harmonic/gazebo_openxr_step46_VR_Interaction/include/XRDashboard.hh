#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>

#include <QImage>

#include "DashboardRenderer.hh"
#include "RobotTelemetrySource.hh"
#include "SystemTelemetry.hh"

// Produces dashboard images on a worker thread so painting never costs time
// inside the 11 ms VR frame budget. The render thread polls TakeImage() and
// uploads what is new.
class XRDashboard
{
public:
    XRDashboard();
    ~XRDashboard();

    // Call from the GUI thread: warms up Qt's fonts before the worker paints.
    void Start();
    void Stop();

    // Paused while the dashboard is hidden.
    void SetActive(bool active);
    void SetFrameStats(double fps, double frameTimeMs, double budgetMs);

    // Returns true and a copy of the newest image if there is one the caller
    // has not seen yet.
    bool TakeImage(QImage &image);

private:
    void Loop();

    DashboardRenderer renderer_;
    std::unique_ptr<RobotTelemetrySource> robot_;
    SystemMonitor monitor_;
    SampleNetworkLatencyProbe latency_;

    std::thread thread_;
    std::mutex mutex_;
    std::condition_variable wake_;
    bool running_ = false;
    bool active_ = true;
    SystemState stats_;
    QImage latest_;
    bool fresh_ = false;
};
