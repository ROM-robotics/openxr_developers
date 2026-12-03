#pragma once

#include <atomic>
#include <memory>

#include <QEvent>
#include <QString>

#include <gz/gui/Plugin.hh>

#include "app/CommandQueue.hh"
#include "config/Settings.hh"

namespace vr
{
class IPlatform;
class IGraphicsContext;
class IGraphicsBackend;
class IXRDriver;
namespace core
{
class CoreEngine;
class Dashboard;
class HmdCalibration;
}
namespace gazebo
{
class GazeboCamera;
class GazeboDriver;
class GazeboScene;
class GazeboTransport;
}
namespace app
{
class VRRenderLoop;
}
}

// gz-gui plugin and composition root. Builds the modules from the profile,
// wires them together and forwards UI requests to the render thread through
// the command queue. No VR logic lives here.
class GazeboOpenXRPlugin : public gz::gui::Plugin
{
    Q_OBJECT

    Q_PROPERTY(QString status READ Status NOTIFY StatusChanged)
    Q_PROPERTY(QString mode READ Mode NOTIFY ModeChanged)

public:
    GazeboOpenXRPlugin();
    ~GazeboOpenXRPlugin() override;

    void LoadConfig(const tinyxml2::XMLElement *pluginElem) override;

    QString Status() const { return status_; }
    QString Mode() const { return mode_; }

    Q_INVOKABLE void CheckRuntime();
    Q_INVOKABLE void StartVR();
    Q_INVOKABLE void StopVR();
    Q_INVOKABLE void RecenterVR();
    Q_INVOKABLE void TestStereoRendering();
    Q_INVOKABLE void StartContinuousTest();
    Q_INVOKABLE void StopContinuousTest();
    // Re-reads the bindings file and applies it without restarting VR.
    Q_INVOKABLE void ReloadBindings();

    Q_INVOKABLE void calibirateQuest();
    Q_INVOKABLE void calibrationReady();
    Q_INVOKABLE void calibrationCancel();
    Q_INVOKABLE void calibrationUiTick();
    Q_INVOKABLE QString calibrationInstruction() const;
    Q_INVOKABLE QString calibrationStatus() const;
    Q_INVOKABLE QString calibrationPhase() const;
    Q_INVOKABLE int calibrationStateNumber() const;
    Q_INVOKABLE int calibrationSeconds() const;
    Q_INVOKABLE int calibrationDuration() const;
    Q_INVOKABLE QString calibrationReportPath() const;

signals:
    void StatusChanged();
    void ModeChanged();

protected:
    bool eventFilter(QObject *object, QEvent *event) override;

private:
    void SetStatus(const QString &status);
    // From the render thread: delivered on the GUI thread (thread rule 3).
    void PostStatus(const std::string &status);
    void PostMode(const std::string &mode);
    void Push(vr::app::Command::Type type);
    void Validate();

    QString status_ = "OpenXR not initialized";
    QString mode_;
    vr::app::CommandQueue commands_;
    vr::config::Settings settings_;  // read-only after construction
    std::string blockReason_;

    // Declaration order is the reverse of the shutdown order (REFACTOR.md
    // section 7): the XR driver goes first, gz-transport last.
    std::shared_ptr<vr::gazebo::GazeboTransport> transport_;
    std::unique_ptr<vr::IPlatform> platform_;
    std::unique_ptr<vr::IGraphicsContext> graphicsContext_;
    std::unique_ptr<vr::IGraphicsBackend> graphics_;
    std::unique_ptr<vr::gazebo::GazeboScene> scene_;
    std::unique_ptr<vr::gazebo::GazeboDriver> simulator_;
    std::unique_ptr<vr::gazebo::GazeboCamera> camera_;
    std::unique_ptr<vr::core::HmdCalibration> calibration_;
    std::unique_ptr<vr::core::CoreEngine> core_;
    std::unique_ptr<vr::core::Dashboard> dashboard_;
    std::unique_ptr<vr::IXRDriver> xr_;
    std::unique_ptr<vr::app::VRRenderLoop> loop_;
};
