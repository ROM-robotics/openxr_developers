#include "app/GazeboOpenXRPlugin.hh"

#include <cstdlib>
#include <iostream>

#include <QMetaObject>
#include <QQuickWindow>

#include <gz/gui/Application.hh>
#include <gz/gui/GuiEvents.hh>
#include <gz/gui/MainWindow.hh>
#include <gz/plugin/Register.hh>
#include <openxr/openxr.h>

#include "app/VRRenderLoop.hh"
#include "config/ProfileLoader.hh"
#include "config/ProfileValidator.hh"
#include "config/RequirementChecker.hh"
#include "core/CoreEngine.hh"
#include "core/tracking/HmdCalibration.hh"
#include "core/visualization/dashboard/Dashboard.hh"
#include "graphics/opengl/OpenGLBackend.hh"
#include "interfaces/IPlatform.hh"
#include "simulators/gazebo_harmonic/gui/GazeboCamera.hh"
#include "simulators/gazebo_harmonic/gui/GazeboDriver.hh"
#include "simulators/gazebo_harmonic/gui/GazeboRobotTelemetrySource.hh"
#include "simulators/gazebo_harmonic/gui/GazeboScene.hh"
#include "simulators/gazebo_harmonic/gui/GazeboTransport.hh"
#include "xr/openxr/OpenXRDriver.hh"

namespace
{
const char *Env(const char *name)
{
    return std::getenv(name);
}

void Report(const vr::config::Messages &messages)
{
    for (const auto &warning : messages.warnings)
        std::cout << "[Settings] warning: " << warning << std::endl;
    for (const auto &error : messages.errors)
        std::cerr << "[Settings] error: " << error << std::endl;
}
}

GazeboOpenXRPlugin::GazeboOpenXRPlugin()
{
    using namespace vr;

    // 1. Configuration: defaults -> profile -> environment, for the real OS.
    platform_ = CreatePlatform();
    const auto os = platform_->DetectOS();
    config::Messages messages;
    settings_ = config::ProfileLoader::Load(config::DefaultProfilePath(Env),
                                            os.family, Env, messages);
    settings_.Log(std::cout);
    Report(messages);
    Validate();

    // 2. Backends. Platform and graphics API are chosen at compile time.
    graphicsContext_ = platform_->CreateGraphicsContext();
    graphics_ = std::make_unique<graphics::OpenGLBackend>();
    transport_ = std::make_shared<gazebo::GazeboTransport>();
    scene_ = std::make_unique<gazebo::GazeboScene>();
    simulator_ = std::make_unique<gazebo::GazeboDriver>(*scene_, transport_);
    simulator_->SetRaycastDebug(settings_.selectDebug);
    simulator_->SetSelectionColor(settings_.selectionColor);
    camera_ = std::make_unique<gazebo::GazeboCamera>(*scene_, *graphics_);
    camera_->SetAntiAliasing(settings_.msaa);
    camera_->SetDumpDirectory(settings_.dumpDir);

    xr::OpenXRDriverOptions options;
    options.renderScale = settings_.renderScale;
    options.fovOverscan = settings_.fovOverscan;
    options.refreshHz = settings_.refreshHz;
    options.disableWindowVsync = !settings_.vsync;
    options.device = settings_.device;
    options.fallbackDevice = settings_.fallbackDevice;
    options.expectedDevice = settings_.expectedDevice;
    options.devices = settings_.devices;
    xr_ = std::make_unique<xr::OpenXRDriver>(*graphicsContext_, *graphics_,
                                            options);

    // 3. Core.
    calibration_ = std::make_unique<core::HmdCalibration>();
    if (!platform_->ConfigDir().empty())
        calibration_->SetReportDirectory(platform_->ConfigDir() + "/gazebo_openxr");
    core_ = std::make_unique<core::CoreEngine>();
    core_->Configure(settings_.ToCore());
    core_->Controller().SetBindings(settings_.bindings);
    core_->Controller().LogBindings();
    core_->SetCalibration(calibration_.get());
    mode_ = QString::fromStdString(core_->ModeName());

    if (settings_.dashboard)
    {
        std::unique_ptr<core::RobotTelemetrySource> robot;
        if (settings_.dashboardSource == "gazebo")
            robot = std::make_unique<gazebo::GazeboRobotTelemetrySource>(
                settings_.dashboardModel);
        dashboard_ = std::make_unique<core::Dashboard>(
            std::move(robot), platform_->CreateSystemTelemetry());
    }

    loop_ = std::make_unique<app::VRRenderLoop>(
        app::VRRenderLoop::Parts{*xr_, *scene_, *simulator_, *camera_, *core_,
                                 dashboard_.get(), settings_},
        commands_, [this](const std::string &s) { PostStatus(s); },
        [this](const std::string &m) { PostMode(m); });
}

void GazeboOpenXRPlugin::Validate()
{
    using namespace vr::config;
    const auto os = platform_->DetectOS();
    Messages validation;
    const bool profileOk =
        ProfileValidator::Validate(settings_, os.family, validation);
    Report(validation);

    SystemFacts facts;
    facts.osId = os.id;
    facts.osVersion = os.version;
    facts.openxrLoader =
        std::to_string(XR_VERSION_MAJOR(XR_CURRENT_API_VERSION)) + "." +
        std::to_string(XR_VERSION_MINOR(XR_CURRENT_API_VERSION)) + "." +
        std::to_string(XR_VERSION_PATCH(XR_CURRENT_API_VERSION));
    facts.activeRuntime = platform_->ActiveOpenXRRuntime();
    facts.gzSim = VR_GZ_SIM_VERSION;
    facts.gpuVendor = platform_->GpuVendor();
    facts.gpuDriver = platform_->GpuDriverVersion();
    const auto results = RequirementChecker::Run(settings_.requirements, facts);
    RequirementChecker::Log(results);

    if (!profileOk || RequirementChecker::MustStop(settings_.requirements, results))
        blockReason_ = "Profile or requirement check failed; see terminal";
}

GazeboOpenXRPlugin::~GazeboOpenXRPlugin()
{
    // Shutdown order: stop accepting commands, close the XR session and
    // instance, join the dashboard worker; gz-transport is destroyed last
    // (member order).
    commands_.Close();
    loop_.reset();
    if (xr_)
        xr_->Shutdown();
    xr_.reset();
    if (dashboard_)
        dashboard_->Stop();
}

void GazeboOpenXRPlugin::LoadConfig(const tinyxml2::XMLElement *)
{
    this->title = "Gazebo OpenXR";
    if (dashboard_)
        dashboard_->Start();
    if (!blockReason_.empty())
    {
        loop_->BlockStart(blockReason_);
        SetStatus(QString::fromStdString(blockReason_));
    }

    auto *mainWindow = gz::gui::App()->findChild<gz::gui::MainWindow *>();
    if (mainWindow)
    {
        mainWindow->installEventFilter(this);
        if (auto *quickWindow = mainWindow->QuickWindow())
            graphicsContext_->SetPresentWindow(
                static_cast<std::uintptr_t>(quickWindow->winId()));
        std::cout << "[GazeboOpenXR] Render event filter installed" << std::endl;
    }
}

bool GazeboOpenXRPlugin::eventFilter(QObject *object, QEvent *event)
{
    if (event->type() == gz::gui::events::Render::kType)
        loop_->RunFrame();
    return QObject::eventFilter(object, event);
}

void GazeboOpenXRPlugin::SetStatus(const QString &status)
{
    status_ = status;
    emit StatusChanged();
    std::cout << "[GazeboOpenXR] " << status.toStdString() << std::endl;
}

void GazeboOpenXRPlugin::PostStatus(const std::string &status)
{
    const QString text = QString::fromStdString(status);
    QMetaObject::invokeMethod(this, [this, text]() { SetStatus(text); },
                              Qt::QueuedConnection);
}

void GazeboOpenXRPlugin::PostMode(const std::string &mode)
{
    const QString text = QString::fromStdString(mode);
    QMetaObject::invokeMethod(
        this,
        [this, text]()
        {
            mode_ = text;
            emit ModeChanged();
        },
        Qt::QueuedConnection);
}

void GazeboOpenXRPlugin::Push(vr::app::Command::Type type)
{
    commands_.Push({type, nullptr});
}

void GazeboOpenXRPlugin::CheckRuntime()
{
    Push(vr::app::Command::Type::CheckRuntime);
}

void GazeboOpenXRPlugin::StartVR()
{
    SetStatus("Requesting OpenXR session...");
    Push(vr::app::Command::Type::StartVR);
}

void GazeboOpenXRPlugin::StopVR()
{
    Push(vr::app::Command::Type::StopVR);
}

void GazeboOpenXRPlugin::RecenterVR()
{
    Push(vr::app::Command::Type::Recenter);
    SetStatus("Recenter requested; hold the desired neutral pose");
}

void GazeboOpenXRPlugin::TestStereoRendering()
{
    SetStatus("Requesting stereo render diagnostic...");
    Push(vr::app::Command::Type::TestStereo);
}

void GazeboOpenXRPlugin::StartContinuousTest()
{
    SetStatus("Requesting continuous stereo test...");
    Push(vr::app::Command::Type::StartContinuousTest);
}

void GazeboOpenXRPlugin::StopContinuousTest()
{
    Push(vr::app::Command::Type::StopContinuousTest);
}

void GazeboOpenXRPlugin::ReloadBindings()
{
    // File I/O stays on the GUI thread (thread rule 5); the render thread
    // only receives the parsed result.
    const std::string path = !settings_.legacyControlsPath.empty()
        ? settings_.legacyControlsPath : settings_.bindingsPath;
    if (path.empty())
    {
        SetStatus("No bindings file configured");
        return;
    }
    vr::config::Messages messages;
    auto bindings = std::make_shared<vr::core::BindingSet>();
    bool ok = vr::config::ProfileLoader::LoadBindings(path, *bindings, messages);
    if (ok)
    {
        auto candidate = settings_;
        candidate.bindings = *bindings;
        ok = vr::config::ProfileValidator::Validate(
            candidate, platform_->DetectOS().family, messages);
    }
    Report(messages);
    if (!ok)
    {
        SetStatus("Bindings not reloaded; see terminal");
        return;
    }
    commands_.Push({vr::app::Command::Type::ReloadBindings, std::move(bindings)});
    SetStatus("Reloading bindings from " + QString::fromStdString(path));
}

void GazeboOpenXRPlugin::calibirateQuest()
{
    // Start only while the VR session runs, so tracked poses arrive.
    if (!loop_->SessionRunning())
    {
        SetStatus("Please start VR Session before calibration");
        return;
    }
    calibration_->calibirateQuest();
}
void GazeboOpenXRPlugin::calibrationReady() { calibration_->ReadyForState(); }
void GazeboOpenXRPlugin::calibrationCancel() { calibration_->Cancel(); }
void GazeboOpenXRPlugin::calibrationUiTick() { calibration_->Tick(); }
QString GazeboOpenXRPlugin::calibrationInstruction() const
{
    return QString::fromStdString(calibration_->GetSnapshot().instruction);
}
QString GazeboOpenXRPlugin::calibrationStatus() const
{
    return QString::fromStdString(calibration_->GetSnapshot().status);
}
QString GazeboOpenXRPlugin::calibrationPhase() const
{
    return QString::fromStdString(calibration_->GetSnapshot().phase);
}
int GazeboOpenXRPlugin::calibrationStateNumber() const
{
    return calibration_->GetSnapshot().state;
}
int GazeboOpenXRPlugin::calibrationSeconds() const
{
    return calibration_->GetSnapshot().seconds;
}
int GazeboOpenXRPlugin::calibrationDuration() const
{
    return calibration_->GetSnapshot().duration;
}
QString GazeboOpenXRPlugin::calibrationReportPath() const
{
    return QString::fromStdString(calibration_->GetSnapshot().resultPath);
}

GZ_ADD_PLUGIN(GazeboOpenXRPlugin, gz::gui::Plugin)
