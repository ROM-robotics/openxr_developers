#include "GazeboOpenXR.hh"

#include <cstdlib>
#include <iostream>

#include <QMetaObject>
#include <QQuickWindow>

#include <gz/gui/Application.hh>
#include <gz/gui/GuiEvents.hh>
#include <gz/gui/MainWindow.hh>
#include <gz/plugin/Register.hh>

// AKM ADD
GazeboOpenXR::GazeboOpenXR()
{
    runtime_.SetCalibrationPoseObserver(
        [this](const XrPosef &headPose)
        {
            calibration_.AddOpenXRPose(headPose);
        }
    );
    runtime_.SetTrackedViewsObserver(
        [this](const XrView &leftView, const XrView &rightView)
        {
            worldBridge_.Connect();
            UpdateControls();
            UpdateDashboard();
            return xrCamera_.UpdateTrackedViews(leftView, rightView);
        }
    );
    xrCamera_.SetObjectPoseSink(
        [this](const std::string &model, const gz::math::Pose3d &pose)
        {
            worldBridge_.HoldObject(model, pose);
        }
    );
    xrCamera_.SetObjectReleaseSink(
        [this](const std::string &model)
        {
            worldBridge_.ReleaseObject(model);
        }
    );
    xrCamera_.SetEligibleFilter(
        [this](const std::string &model)
        {
            return worldBridge_.IsEligible(model);
        }
    );
    xrCamera_.SetHapticSink(
        [this](unsigned int hand, float amplitude, float seconds)
        {
            runtime_.Input().Vibrate(hand, amplitude, seconds);
        }
    );
    LoadControls();
}
// AKM END

void GazeboOpenXR::LoadControls()
{
    // GZ_OPENXR_CONTROLS names the file; otherwise the per-user one is tried.
    // Without a file the built-in defaults in XRControls.cc apply.
    std::string path;
    if (const char *env = std::getenv("GZ_OPENXR_CONTROLS"))
        path = env;
    else if (const char *home = std::getenv("XDG_CONFIG_HOME"))
        path = std::string(home) + "/gazebo_openxr/controls.conf";
    if (!path.empty() && !controls_.LoadFile(path))
        std::cout << "[XRControls] No controls file at " << path
                  << "; using the defaults" << std::endl;
    for (const auto &binding : controls_.Bindings())
        std::cout << "[XRControls] " << XRControls::Name(binding.action)
                  << " = " << XRControls::Name(binding.button) << std::endl;
}

// Reads the buttons once per frame and runs the actions bound to them.
// Every mapping decision is in XRControls; this is only what each action does.
void GazeboOpenXR::UpdateControls()
{
    const auto &left = runtime_.Input().Hand(0);
    const auto &right = runtime_.Input().Hand(1);

    for (const auto &press : controls_.Update(left, right))
    {
        bool handled = true;
        switch (press.action)
        {
            case Action::Pause:
                worldBridge_.TogglePause();
                break;
            case Action::Recenter:
                xrCamera_.RequestRecenter();
                break;
            case Action::ResetWorld:
                worldBridge_.ResetWorld();
                break;
            case Action::CycleDashboard:
                CycleDashboard();
                break;
            default:
                handled = false;  // Select, Grab and Sprint are held, not pressed
        }
        if (handled)
            runtime_.Input().Vibrate(press.hand, 0.5f, 0.05f);
    }

    // Object picking reads trigger and grip, so give it the mapped values.
    xrCamera_.SetControllerStates(controls_.Remap(left, 0),
                                  controls_.Remap(right, 1));
    xrCamera_.SetSpeedScale(controls_.Value(Action::Sprint) > 0.5f ? 2.5 : 1.0);
}

void GazeboOpenXR::CycleDashboard()
{
    using Mode = XRRuntime::DashboardMode;
    const Mode next = runtime_.GetDashboardMode() == Mode::Wrist ? Mode::Hud
        : (runtime_.GetDashboardMode() == Mode::Hud ? Mode::Off : Mode::Wrist);
    runtime_.SetDashboardMode(next);
    std::cout << "[XRDashboard] mode "
              << (next == Mode::Wrist ? "wrist"
                  : (next == Mode::Hud ? "hud" : "off")) << std::endl;
}

void GazeboOpenXR::UpdateDashboard()
{
    const bool visible =
        runtime_.GetDashboardMode() != XRRuntime::DashboardMode::Off;
    dashboard_.SetActive(visible);
    if (!visible)
        return;
    const auto stats = runtime_.GetFrameStats();
    dashboard_.SetFrameStats(stats.fps, stats.frameTimeMs, stats.budgetMs);

    // At most one upload per frame, and only when the worker has a new image.
    QImage image;
    if (dashboard_.TakeImage(image) && !image.isNull())
    {
        runtime_.UpdateDashboardImage(image.constBits(),
                                      static_cast<uint32_t>(image.width()),
                                      static_cast<uint32_t>(image.height()));
    }
}

GazeboOpenXR::~GazeboOpenXR() = default;

void GazeboOpenXR::LoadConfig(
    const tinyxml2::XMLElement *)
{
    this->title = "Gazebo OpenXR";
    dashboard_.Start();

    auto *mainWindow =
        gz::gui::App()->findChild<gz::gui::MainWindow *>();

    if (mainWindow)
    {
        mainWindow->installEventFilter(this);
        if (auto *quickWindow = mainWindow->QuickWindow())
            runtime_.SetWindowDrawable(
                static_cast<unsigned long>(quickWindow->winId()));

        std::cout
            << "[GazeboOpenXR] Render event filter installed"
            << std::endl;
    }
}

QString GazeboOpenXR::Status() const
{
    return status_;
}

void GazeboOpenXR::SetStatus(
    const QString &status)
{
    status_ = status;

    emit StatusChanged();

    std::cout << "[GazeboOpenXR] "
              << status.toStdString()
              << std::endl;
}

void GazeboOpenXR::PostStatus(
    const QString &status)
{
    QMetaObject::invokeMethod(
        this,
        [this, status]()
        {
            SetStatus(status);
        },
        Qt::QueuedConnection
    );
}

void GazeboOpenXR::CheckRuntime()
{
    checkRequested_.store(true);
}

void GazeboOpenXR::StartVR()
{
    SetStatus("Requesting OpenXR session...");
    startRequested_.store(true);
}

// AKM ADD
void GazeboOpenXR::calibirateQuest()
{
    // Start only if the VR session is alive and tracking is available.
    if (!runtime_.IsSessionRunning()) {
        PostStatus("Please start VR Session before calibration");
        return;
    }
    calibration_.calibirateQuest();
}
void GazeboOpenXR::calibrationReady() { calibration_.ReadyForState(); }
void GazeboOpenXR::calibrationCancel() { calibration_.Cancel(); }
void GazeboOpenXR::calibrationUiTick() { calibration_.Tick(); }
QString GazeboOpenXR::calibrationInstruction() const
{ return QString::fromStdString(calibration_.GetSnapshot().instruction); }
QString GazeboOpenXR::calibrationStatus() const
{ return QString::fromStdString(calibration_.GetSnapshot().status); }
QString GazeboOpenXR::calibrationPhase() const
{ return QString::fromStdString(calibration_.GetSnapshot().phase); }
int GazeboOpenXR::calibrationStateNumber() const
{ return calibration_.GetSnapshot().state; }
int GazeboOpenXR::calibrationSeconds() const
{ return calibration_.GetSnapshot().seconds; }
int GazeboOpenXR::calibrationDuration() const
{ return calibration_.GetSnapshot().duration; }
QString GazeboOpenXR::calibrationReportPath() const
{ return QString::fromStdString(calibration_.GetSnapshot().resultPath); }
// AKM END


void GazeboOpenXR::StopVR()
{
    stopRequested_.store(true);
}

void GazeboOpenXR::RecenterVR()
{
    xrCamera_.RequestRecenter();
    SetStatus("Recenter requested; hold the desired neutral pose");
}

void GazeboOpenXR::TestStereoRendering()
{
    SetStatus("Requesting stereo render diagnostic...");
    stereoDiagnosticRequested_.store(true);
}

void GazeboOpenXR::StartContinuousTest()
{
    SetStatus("Requesting continuous stereo test...");
    continuousTestRequested_.store(true);
}

void GazeboOpenXR::StopContinuousTest()
{
    continuousTestStopRequested_.store(true);
}

void GazeboOpenXR::RunStereoDiagnostic(bool requested)
{
    if (cameraCreationFailed_)
    {
        if (requested)
        {
            PostStatus("Stereo camera creation failed; see terminal");
        }
        return;
    }
    if (!xrCamera_.FindScene())
    {
        if (requested)
        {
            stereoDiagnosticRequested_.store(true);
        }
        return;
    }
    if (!xrCamera_.CreateStereoCameras())
    {
        cameraCreationFailed_ = true;
        PostStatus("Stereo camera creation failed; see terminal");
        return;
    }

    const bool alreadyAttempted = xrCamera_.StereoRenderAttempted();
    const bool rendered = xrCamera_.RenderStereoDiagnostic();
    const bool validated = rendered && xrCamera_.ValidateStereoTextures();
    const bool blitted = validated && xrCamera_.TestFramebufferBlit();
    if (!alreadyAttempted || requested)
    {
        PostStatus(!rendered
            ? "Coordinated stereo render failed; see terminal"
            : !validated
                ? "Stereo texture validation failed; see terminal"
                : blitted
                    ? "Framebuffer blit succeeded (diagnostic)"
                    : "Framebuffer blit failed; see terminal");
    }
}

bool GazeboOpenXR::ServiceStereo(bool requested, bool continuous,
                                 bool renderUntrackedFrame)
{
    const bool alreadyAttempted = xrCamera_.StereoRenderAttempted();
    RunStereoDiagnostic(requested);
    const bool texturesReady =
        xrCamera_.GetLeftTextureId() && xrCamera_.GetRightTextureId();
    if (continuous &&
        (cameraCreationFailed_ ||
         (xrCamera_.StereoRenderAttempted() && !texturesReady) ||
         (renderUntrackedFrame && alreadyAttempted && texturesReady &&
          !xrCamera_.UpdateStereoFrame())))
    {
        cameraUpdateFailed_ = true;
        continuousTestActive_ = false;
        continuousTestAnnounced_ = false;
        return false;
    }
    if (continuousTestActive_ && !continuousTestAnnounced_ && texturesReady)
    {
        continuousTestAnnounced_ = true;
        PostStatus("Continuous stereo test running");
    }
    return true;
}

bool GazeboOpenXR::eventFilter(
    QObject *_obj,
    QEvent *_event)
{
    if (_event->type() == gz::gui::events::Render::kType)
    {
        OnRender();
    }

    return QObject::eventFilter(_obj, _event);
}

void GazeboOpenXR::OnRender()
{
    if (stopRequested_.exchange(false))
    {
        startRequested_.store(false);
        stereoDiagnosticRequested_.store(false);
        continuousTestRequested_.store(false);
        continuousTestStopRequested_.store(false);
        continuousTestActive_ = false;
        continuousTestAnnounced_ = false;

        if (runtime_.RequestStop())
        {
            if (runtime_.GetSession() == XR_NULL_HANDLE)
            {
                xrCamera_.Reset();
                cameraCreationFailed_ = false;
                cameraUpdateFailed_ = false;
                PostStatus("OpenXR Session Stopped");
            }
            else
            {
                PostStatus("Stopping OpenXR Session...");
            }
        }
        else
        {
            PostStatus(
                QString::fromStdString(runtime_.GetStatus()));
        }
    }

    if (continuousTestStopRequested_.exchange(false))
    {
        continuousTestActive_ = false;
        continuousTestAnnounced_ = false;
        PostStatus(runtime_.IsSessionRunning()
            ? "Continuous test stopped; VR rendering continues"
            : "Continuous stereo test stopped");
    }
    if (continuousTestRequested_.exchange(false))
    {
        if (cameraUpdateFailed_)
        {
            PostStatus("Stereo update failed; Stop VR Session to reset");
        }
        else
        {
            continuousTestActive_ = true;
            continuousTestAnnounced_ = false;
        }
    }

    if (checkRequested_.exchange(false))
    {
        runtime_.Initialize();
        PostStatus(QString::fromStdString(runtime_.GetStatus()));
    }

    if (startRequested_.exchange(false) &&
        !sessionCreated_.load())
    {
        if (!runtime_.Initialize())
        {
            PostStatus(
                QString::fromStdString(runtime_.GetStatus()));
            return;
        }

        if (!runtime_.CreateSessionFromCurrentContext())
        {
            PostStatus(
                QString::fromStdString(runtime_.GetStatus()));
            return;
        }

        sessionCreated_.store(true);
        PostStatus("OpenXR Session Created");
    }

    const bool diagnosticRequested = stereoDiagnosticRequested_.exchange(false);
    if ((!sessionCreated_.load() || !runtime_.IsSessionRunning()) &&
        (diagnosticRequested || continuousTestActive_) && !cameraUpdateFailed_)
    {
        if (!ServiceStereo(diagnosticRequested, continuousTestActive_))
        {
            PostStatus("Stereo frame update failed; Stop VR Session to reset");
        }
    }

    if (!sessionCreated_.load())
    {
        return;
    }

    if (runtime_.GetSession() == XR_NULL_HANDLE)
    {
        sessionCreated_.store(false);
        xrCamera_.Reset();
        viewInspectionAttempted_ = false;
        cameraCreationFailed_ = false;
        cameraUpdateFailed_ = false;
        swapchainCreationFailed_ = false;
        PostStatus("OpenXR Session Stopped");
        return;
    }

    const bool wasRunning = runtime_.IsSessionRunning();

    if (!runtime_.PollEvents())
    {
        PostStatus(QString::fromStdString(runtime_.GetStatus()));
        sessionCreated_.store(runtime_.GetSession() != XR_NULL_HANDLE);
        if (runtime_.GetSession() == XR_NULL_HANDLE)
        {
            xrCamera_.Reset();
            viewInspectionAttempted_ = false;
            cameraCreationFailed_ = false;
            cameraUpdateFailed_ = false;
            swapchainCreationFailed_ = false;
        }
        return;
    }

    if (runtime_.GetSession() == XR_NULL_HANDLE)
    {
        sessionCreated_.store(false);
        xrCamera_.Reset();
        viewInspectionAttempted_ = false;
        cameraCreationFailed_ = false;
        cameraUpdateFailed_ = false;
        swapchainCreationFailed_ = false;
        PostStatus("OpenXR Session Stopped");
        return;
    }

    if (runtime_.IsSessionRunning())
    {
        if (!wasRunning)
        {
            PostStatus("VR Frame Loop Running");
        }

        if (!viewInspectionAttempted_)
        {
            viewInspectionAttempted_ = true;
            if (!runtime_.InspectViewConfiguration())
            {
                PostStatus(QString::fromStdString(runtime_.GetStatus()));
            }
        }

        if (!cameraUpdateFailed_ &&
            !ServiceStereo(diagnosticRequested, true, false))
        {
            const QString error =
                "Stereo frame update failed; Stop VR Session to reset";
            if (!runtime_.RequestStop())
            {
                PostStatus(error + "\n" +
                    QString::fromStdString(runtime_.GetStatus()));
            }
            else
            {
                PostStatus(error);
            }
        }

        if (!swapchainCreationFailed_ &&
            !runtime_.AreColorSwapchainsReady())
        {
        if (!runtime_.CreateColorSwapchains())
            {
                swapchainCreationFailed_ = true;
                const QString error =
                    QString::fromStdString(runtime_.GetStatus());
                if (!runtime_.RequestStop())
                {
                    PostStatus(error + "\n" +
                        QString::fromStdString(runtime_.GetStatus()));
                }
                else
                {
                    PostStatus(error);
                }
            }
            else
            {
                PostStatus("Stereo swapchains ready (diagnostic)");
            }
        }

        if (runtime_.AreColorSwapchainsReady())
        {
            uint32_t leftWidth = 0, leftHeight = 0;
            uint32_t rightWidth = 0, rightHeight = 0;
            if (runtime_.GetEyeResolution(0, leftWidth, leftHeight) &&
                runtime_.GetEyeResolution(1, rightWidth, rightHeight) &&
                !xrCamera_.ConfigureEyeResolution(
                    leftWidth, leftHeight, rightWidth, rightHeight))
            {
                cameraUpdateFailed_ = true;
                PostStatus("Failed to configure Gazebo eye camera resolution");
            }
        }

        const bool previouslySubmitted = runtime_.HasSubmittedProjectionLayer();
        const bool trackingWasUnavailable = runtime_.IsTrackingUnavailable();
        bool frameOk = runtime_.BeginXRFrame();
        if (frameOk)
        {
            frameOk = runtime_.EndXRFrame(
                cameraUpdateFailed_ ? 0 : xrCamera_.GetLeftTextureId(),
                cameraUpdateFailed_ ? 0 : xrCamera_.GetRightTextureId());
        }
        if (!frameOk)
        {
            const QString error = QString::fromStdString(runtime_.GetStatus());
            if (!runtime_.RequestStop())
            {
                PostStatus(error + "\n" +
                    QString::fromStdString(runtime_.GetStatus()));
            }
            else
            {
                PostStatus(error);
            }
        }
        else if (!trackingWasUnavailable && runtime_.IsTrackingUnavailable())
        {
            xrCamera_.HideControllers();
            PostStatus("Tracking unavailable; projection skipped");
        }
        else if (runtime_.HasSubmittedProjectionLayer() &&
                 (!previouslySubmitted || (trackingWasUnavailable &&
                                            !runtime_.IsTrackingUnavailable())))
        {
            PostStatus("Stereo projection layer submitted (diagnostic)");
        }
    }
}

GZ_ADD_PLUGIN(
    GazeboOpenXR,
    gz::gui::Plugin
)
