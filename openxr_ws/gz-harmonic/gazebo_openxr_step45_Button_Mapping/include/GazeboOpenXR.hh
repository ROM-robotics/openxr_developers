#pragma once

#include <QString>
#include <QEvent>
#include <atomic>
// AKM ADD
#include "QuestCalibration.hh"
// AKM END

#include <gz/gui/Plugin.hh>

#include "XRRuntime.hh"
#include "XRCamera.hh"
#include "XRWorldBridge.hh"
#include "XRDashboard.hh"
#include "XRControls.hh"

class GazeboOpenXR : public gz::gui::Plugin
{
    Q_OBJECT

    Q_PROPERTY(QString status
               READ Status
               NOTIFY StatusChanged)

public:
    GazeboOpenXR();
    ~GazeboOpenXR() override;

    void LoadConfig(
        const tinyxml2::XMLElement *_pluginElem
    ) override;

    QString Status() const;

    Q_INVOKABLE void CheckRuntime();
    Q_INVOKABLE void StartVR();
    Q_INVOKABLE void StopVR();
    Q_INVOKABLE void RecenterVR();
    Q_INVOKABLE void TestStereoRendering();
    Q_INVOKABLE void StartContinuousTest();
    Q_INVOKABLE void StopContinuousTest();

    // AKM ADD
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
    // AKM END


signals:
    void StatusChanged();

protected:
    bool eventFilter(
        QObject *_obj,
        QEvent *_event
    ) override;

private:
    XRRuntime runtime_;
    XRCamera xrCamera_;
    XRWorldBridge worldBridge_;
    XRDashboard dashboard_;
    XRControls controls_;
    void LoadControls();
    void UpdateControls();
    void CycleDashboard();
    void UpdateDashboard();
    bool viewInspectionAttempted_ = false;
    bool cameraCreationFailed_ = false;
    bool swapchainCreationFailed_ = false;
    bool continuousTestActive_ = false;
    bool continuousTestAnnounced_ = false;
    bool cameraUpdateFailed_ = false;

    QString status_ = "OpenXR not initialized";

    std::atomic<bool> checkRequested_{false};
    std::atomic<bool> startRequested_{false};
    std::atomic<bool> stopRequested_{false};
    std::atomic<bool> stereoDiagnosticRequested_{false};
    std::atomic<bool> continuousTestRequested_{false};
    std::atomic<bool> continuousTestStopRequested_{false};
    std::atomic<bool> sessionCreated_{false};

    void SetStatus(const QString &status);
    void PostStatus(const QString &status);
    void OnRender();
    void RunStereoDiagnostic(bool requested);
    bool ServiceStereo(bool requested, bool continuous,
                       bool renderUntrackedFrame = true);

    // AKM ADD
    QuestCalibration calibration_;
    // AKM END

};
