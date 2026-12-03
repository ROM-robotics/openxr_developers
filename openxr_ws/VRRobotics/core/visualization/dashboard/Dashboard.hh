#pragma once

#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

#include <QImage>

#include "core/visualization/dashboard/DashboardRenderer.hh"
#include "core/visualization/dashboard/RobotTelemetrySource.hh"
#include "interfaces/IPlatform.hh"

namespace vr::core
{
// Produces dashboard images on its own worker thread so painting never costs
// time inside the VR frame budget. The worker only makes a CPU image; the
// render thread polls TakeImage() and uploads to the OpenXR quad layer
// (thread rule 6). Formerly XRDashboard.
class Dashboard
{
public:
    // `system` may be null (no CPU/GPU load shown).
    Dashboard(std::unique_ptr<RobotTelemetrySource> robot,
              std::unique_ptr<ISystemTelemetry> system);
    ~Dashboard();

    // Call from the GUI thread: warms up Qt's fonts before the worker paints.
    void Start();
    void Stop();

    // Paused while the dashboard is hidden.
    void SetActive(bool active);
    void SetFrameStats(double fps, double frameTimeMs, double budgetMs);
    void SetMode(const std::string &mode);

    // Returns true and the newest image if the caller has not seen it yet.
    bool TakeImage(QImage &image);

private:
    void Loop();

    DashboardRenderer renderer_;
    std::unique_ptr<RobotTelemetrySource> robot_;
    std::unique_ptr<ISystemTelemetry> system_;
    SampleNetworkLatencyProbe latency_;

    std::thread thread_;
    std::mutex mutex_;
    std::condition_variable wake_;
    bool running_ = false;
    bool active_ = true;
    SystemState stats_;
    std::string mode_;
    QImage latest_;
    bool fresh_ = false;
};
}
