#include "core/CoreEngine.hh"

#include <algorithm>
#include <cctype>

#include "core/tracking/HmdCalibration.hh"

namespace vr::core
{
CoreEngine::CoreEngine()
    : haptics_(events_),
      controller_(events_),
      interaction_(events_),
      grasping_(events_)
{
}

void CoreEngine::Configure(const CoreSettings &settings)
{
    settings_ = settings;
    interaction_.SetEnabled(settings.interaction);
    interaction_.SetMaxRayDistance(settings.rayDistance);
    grasping_.SetEnabled(settings.grasping);
    locomotion_.SetEnabled(settings.locomotion);
    locomotion_.SetSettings(settings.locomotionSettings);
    haptics_.SetEnabled(settings.haptic);
    visualization_.SetDashboardMode(settings.dashboard);
}

std::string CoreEngine::ModeName() const
{
    std::string name = Name(controller_.Mode());
    std::transform(name.begin(), name.end(), name.begin(),
                   [](unsigned char c) { return std::toupper(c); });
    return name;
}

void CoreEngine::HandlePresses(
    ISimulatorDriver &simulator,
    const std::vector<ControllerManager::Press> &presses)
{
    for (const auto &press : presses)
    {
        bool handled = true;
        switch (press.action)
        {
            case Action::Pause:
                simulator.TogglePause();
                break;
            case Action::Recenter:
                tracking_.RequestRecenter();
                break;
            case Action::ResetWorld:
                simulator.ResetWorld();
                break;
            case Action::CycleDashboard:
                visualization_.CycleDashboard();
                break;
            case Action::CycleMode:
                controller_.CycleMode();  // publishes ModeChanged itself
                handled = false;
                break;
            default:
                handled = false;  // held actions are read as values
        }
        if (handled)
            events_.Publish({CoreEvent::Type::ActionPressed, press.hand, {},
                             Name(press.action)});
    }
}

CoreFrameResult CoreEngine::Update(ISimulatorDriver &simulator,
                                   const InputFrame &input,
                                   const std::array<EyeView, 2> &eyes,
                                   double now)
{
    if (settings_.controller)
        HandlePresses(simulator, controller_.Update(input));

    if (calibration_)
    {
        // Head centre: eye midpoint with the left eye orientation.
        calibration_->AddPose(gz::math::Pose3d(
            (eyes[0].pose.Pos() + eyes[1].pose.Pos()) * 0.5,
            eyes[0].pose.Rot()));
    }

    tracking_.Update(eyes[0].pose, eyes[1].pose);
    const Axis2 walk = controller_.AxisValue(Action::Walk);
    const Axis2 turn = controller_.AxisValue(Action::Turn);
    locomotion_.Update(anchor_, TrackingToWorld(), eyes[0].pose, walk, turn.x,
                       controller_.Value(Action::Sprint) > 0.5f, now);

    const auto trackingToWorld = TrackingToWorld();
    std::array<ControllerMapper::HandWorld, 2> hands;
    for (unsigned int i = 0; i < 2; ++i)
    {
        hands[i] = ControllerMapper::Map(
            trackingToWorld, input.hands[i],
            controller_.HandValue(Action::Select, i),
            controller_.HandValue(Action::Grab, i));
    }

    CoreFrameResult result = Interact(simulator, hands, now);
    result.trackingToWorld = trackingToWorld;
    for (unsigned int i = 0; i < 2; ++i)
        result.eyeWorld[i] = *trackingToWorld * eyes[i].pose;
    return result;
}

CoreFrameResult CoreEngine::HideControllers(ISimulatorDriver &simulator,
                                            double now)
{
    controller_.ClearInputs();
    CoreFrameResult result = Interact(simulator, {}, now);
    result.trackingToWorld = TrackingToWorld();
    return result;
}

CoreFrameResult CoreEngine::Interact(
    ISimulatorDriver &simulator,
    const std::array<ControllerMapper::HandWorld, 2> &hands, double now)
{
    const double dt = lastInteraction_ < 0.0 ? 0.0 : now - lastInteraction_;
    lastInteraction_ = now;

    const auto pointing =
        interaction_.Update(simulator, hands, grasping_.HoldingAny());
    const auto held = grasping_.Update(simulator, hands, interaction_.Selected());

    InteractionState::Facts facts;
    facts.hovering = !pointing[0].hovered.empty() || !pointing[1].hovered.empty();
    facts.selected = !interaction_.Selected().empty();
    facts.grabbed = grasping_.HoldingAny();
    facts.moved = grasping_.Moved(hands);
    interaction_.UpdateState(facts, dt);

    CoreFrameResult result;
    result.visuals = visualization_.Build(hands, pointing,
                                          interaction_.Selected(), held,
                                          ModeName());
    result.haptics = haptics_.Take();
    return result;
}

void CoreEngine::Reset()
{
    interaction_.Reset();
    grasping_.Reset();
    locomotion_.Reset();
    tracking_.Reset();
    anchor_.Reset();
    controller_.ClearInputs();
    haptics_.Take();
    lastInteraction_ = -1.0;
}
}
