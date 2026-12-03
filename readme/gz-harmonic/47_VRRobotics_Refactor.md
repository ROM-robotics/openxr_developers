# $\color{#00c853}{\text{Step 47 VRRobotics Refactor}}$

Project: [openxr_ws/VRRobotics](../../openxr_ws/VRRobotics)။ [Step 46](./46_VRObjectInteraction.md) ကို baseline အဖြစ်ထားပြီး [REFACTOR.md](../../openxr_ws/gz-harmonic/gazebo_openxr_step46_VR_Interaction/REFACTOR.md) ၏ **Phase 1–8** ကို အကောင်အထည်ဖော်ထားသည်။ Step 46 code ကို မပြင်ပါ။ Phase 9 (Teleport) နှင့် Phase 10 (Windows) ကို မလုပ်ရသေးပါ။

Build၊ run၊ configuration အသုံးပြုပုံ: [openxr_ws/VRRobotics/README.md](../../openxr_ws/VRRobotics/README.md)

## $\color{red}{\text{Phase အလိုက် ရလဒ်}}$

| Phase | ရလဒ် | အဓိကဖိုင် |
|---|---|---|
| 1 Audit and Baseline | Step 46 ကို build ပြီး ctest **17/17 pass** ကို baseline ယူ၊ thread ownership နှင့် file mapping အတည်ပြု | [VRRenderLoop.cc](../../openxr_ws/VRRobotics/app/VRRenderLoop.cc) |
| 2 Core Extract | Pure logic ကို `vr_core` (gz-math သာ) သို့ ခွဲ၊ `CoreEngine` ဖြင့် ပေါင်း | [core/](../../openxr_ws/VRRobotics/core) |
| 3 Configuration | `Settings`၊ YAML profile ၄ မျိုး၊ validator၊ requirement checker၊ `doctor.sh`၊ `controls.conf` ကို ဆက်ဖတ်ပေး | [config/](../../openxr_ws/VRRobotics/config)၊ [profiles/](../../openxr_ws/VRRobotics/profiles) |
| 4 Platform | GLX binding၊ vsync၊ `/proc/stat` + NVML၊ XDG path၊ OS detect ကို `platform/linux` သို့ | [platform/linux/](../../openxr_ws/VRRobotics/platform/linux) |
| 5 OpenXR | `XRRuntime` (1562 lines) ကို Instance / Session / Swapchain / FrameLoop / ActionSet / Haptic / QuadLayer ခွဲ | [xr/openxr/](../../openxr_ws/VRRobotics/xr/openxr) |
| 6 Simulator and Thread | `XRCamera` ကို GazeboCamera / Raycast / Visualization ခွဲ၊ gui/server ခွဲ၊ Command Queue + State Machine | [simulators/gazebo_harmonic/](../../openxr_ws/VRRobotics/simulators/gazebo_harmonic)၊ [app/](../../openxr_ws/VRRobotics/app) |
| 7 Interfaces | ခွဲပြီးသား code မှ interface ၄ ခု ထုတ် | [interfaces/](../../openxr_ws/VRRobotics/interfaces) |
| 8 Device Profile and Mode | Mapping ၂ ဆင့်၊ Interaction Mode state machine၊ Mode Indicator၊ bindings hot-reload | [core/controller/](../../openxr_ws/VRRobotics/core/controller) |

## $\color{red}{\text{ဖိုင်ဟောင်းမှ ဖိုင်အသစ်}}$

| Step 46 | VRRobotics |
|---|---|
| `GazeboOpenXR` | [GazeboOpenXRPlugin](../../openxr_ws/VRRobotics/app/GazeboOpenXRPlugin.cc) (composition root) + [VRRenderLoop](../../openxr_ws/VRRobotics/app/VRRenderLoop.cc) |
| `XRRuntime` | [OpenXRDriver](../../openxr_ws/VRRobotics/xr/openxr/OpenXRDriver.cc)၊ [XRInstance](../../openxr_ws/VRRobotics/xr/openxr/XRInstance.cc)၊ [XRSession](../../openxr_ws/VRRobotics/xr/openxr/XRSession.cc)၊ [XRSwapchain](../../openxr_ws/VRRobotics/xr/openxr/XRSwapchain.cc)၊ [XRFrameLoop](../../openxr_ws/VRRobotics/xr/openxr/XRFrameLoop.cc)၊ [FrameCoordinator](../../openxr_ws/VRRobotics/core/timing/FrameCoordinator.cc)၊ [LinuxGraphicsContext](../../openxr_ws/VRRobotics/platform/linux/LinuxGraphicsContext.cc)၊ [QuestExtensions](../../openxr_ws/VRRobotics/xr/devices/meta_quest/QuestExtensions.cc) |
| `XRInput` | [XRActionSet](../../openxr_ws/VRRobotics/xr/openxr/XRActionSet.cc) (device profile အလိုက် action)၊ [XRHaptic](../../openxr_ws/VRRobotics/xr/openxr/XRHaptic.cc) |
| `XRQuadLayer` | [XRQuadLayer](../../openxr_ws/VRRobotics/xr/openxr/XRQuadLayer.cc) + `OpenGLBackend::UploadRGBA` |
| `XRControls` + `controls.conf` | [ControllerManager](../../openxr_ws/VRRobotics/core/controller/ControllerManager.cc)၊ [Bindings](../../openxr_ws/VRRobotics/core/controller/Bindings.cc)၊ [LegacyControlsConf](../../openxr_ws/VRRobotics/config/LegacyControlsConf.cc) |
| `XRCamera` | [GazeboCamera](../../openxr_ws/VRRobotics/simulators/gazebo_harmonic/gui/GazeboCamera.cc) (stereo သာ)၊ [TrackingOrigin](../../openxr_ws/VRRobotics/core/tracking/TrackingOrigin.cc)၊ [WorldAnchor](../../openxr_ws/VRRobotics/core/tracking/WorldAnchor.hh)၊ [LocomotionManager](../../openxr_ws/VRRobotics/core/locomotion/LocomotionManager.cc) |
| `XRInteractionManager` | [InteractionManager](../../openxr_ws/VRRobotics/core/interaction/InteractionManager.cc)၊ [GraspingManager](../../openxr_ws/VRRobotics/core/grasping/GraspingManager.cc)၊ [HapticManager](../../openxr_ws/VRRobotics/core/haptics/HapticManager.cc)၊ [VisualizationManager](../../openxr_ws/VRRobotics/core/visualization/VisualizationManager.cc)၊ [GazeboVisualization](../../openxr_ws/VRRobotics/simulators/gazebo_harmonic/gui/GazeboVisualization.cc) (highlight) |
| `XRControllerRenderer` | [GazeboVisualization](../../openxr_ws/VRRobotics/simulators/gazebo_harmonic/gui/GazeboVisualization.cc) |
| `XRRaycast` | [GazeboRaycast](../../openxr_ws/VRRobotics/simulators/gazebo_harmonic/gui/GazeboRaycast.cc) (Ogre RayQuery အစား oriented bounding box၊ အောက်ပါ ပြင်ဆင်ချက်ကြည့်) |
| `XRWorldBridge` | [GazeboTransport](../../openxr_ws/VRRobotics/simulators/gazebo_harmonic/gui/GazeboTransport.cc) (+ per-frame snapshot) |
| `XRPoseConverter` | [CoordinateTransformer](../../openxr_ws/VRRobotics/core/tracking/CoordinateTransformer.hh)၊ [XRPoseConversion](../../openxr_ws/VRRobotics/xr/openxr/XRPoseConversion.hh) |
| `XRControllerMapper` | [ControllerMapper](../../openxr_ws/VRRobotics/core/tracking/ControllerMapper.hh) |
| `XRSelectionLogic`၊ `XRInteractionState` | [SelectionLogic](../../openxr_ws/VRRobotics/core/interaction/SelectionLogic.hh)၊ [InteractionState](../../openxr_ws/VRRobotics/core/interaction/InteractionState.hh) |
| `XRGrabLogic`၊ `XRObjectGrab`၊ `XRObjectTransform` | [core/grasping/](../../openxr_ws/VRRobotics/core/grasping) |
| `XRLocomotion` | [Locomotion](../../openxr_ws/VRRobotics/core/locomotion/Locomotion.hh) |
| `QuestCalibration` | [HmdCalibration](../../openxr_ws/VRRobotics/core/tracking/HmdCalibration.cc) |
| `XRDashboard`၊ `DashboardRenderer` | [Dashboard](../../openxr_ws/VRRobotics/core/visualization/dashboard/Dashboard.cc)၊ [DashboardRenderer](../../openxr_ws/VRRobotics/core/visualization/dashboard/DashboardRenderer.cc) (mode pill ထပ်တိုး) |
| `RobotTelemetrySource` | [RobotTelemetrySource](../../openxr_ws/VRRobotics/core/visualization/dashboard/RobotTelemetrySource.cc) (sample)၊ [GazeboRobotTelemetrySource](../../openxr_ws/VRRobotics/simulators/gazebo_harmonic/gui/GazeboRobotTelemetrySource.cc) |
| `SystemTelemetry` | [LinuxSystemTelemetry](../../openxr_ws/VRRobotics/platform/linux/LinuxSystemTelemetry.cc) |
| `TextureBlit`၊ `TextureValidation` | [graphics/opengl/](../../openxr_ws/VRRobotics/graphics/opengl) (GLX check ကို `glGetString` ဖြင့် အစားထိုး) |
| `VRGrabSystem` | [server/VRGrabSystem](../../openxr_ws/VRRobotics/simulators/gazebo_harmonic/server/VRGrabSystem.cc) (မပြောင်း) |
| `TextureRenderingDiagnostic` | [tools/](../../openxr_ws/VRRobotics/tools/TextureRenderingDiagnostic.cc) |

## $\color{red}{\text{Core Engine ဖွဲ့စည်းပုံ}}$

```mermaid
flowchart LR
    CE["CoreEngine"]
    CEC["CoreEngine()"]
    UPD["Update(simulator, input, eyes, now)"]
    HIDE["HideControllers(simulator, now)"]
    CM["ControllerManager"]
    IM["InteractionManager"]
    GM["GraspingManager"]
    LM["LocomotionManager"]
    VM["VisualizationManager"]
    HM["HapticManager"]
    EB["EventBus"]
    ISD["ISimulatorDriver"]
    GD["GazeboDriver"]
    RAY["Raycast() override"]
    HOLD["HoldEntity() override"]
    VIS["UpdateVisuals() override"]
    IN["InputFrame"]
    VS["VisualizationState"]
    CE --> CEC
    CE --> UPD
    CE --> HIDE
    UPD --> CM
    UPD --> LM
    UPD --> IM
    UPD --> GM
    UPD --> VM
    IM --> EB
    GM --> EB
    CM --> EB
    EB --> HM
    IN --> UPD
    VM --> VS
    IM --> ISD
    GM --> ISD
    GD -.-> ISD
    GD --> RAY
    GD --> HOLD
    GD --> VIS

    classDef cls fill:#1565c0,stroke:#0d47a1,color:#ffffff
    classDef ctor fill:#90caf9,stroke:#1565c0,color:#000000
    classDef fn fill:#c8e6c9,stroke:#2e7d32,color:#000000
    classDef ovr fill:#ef9a9a,stroke:#c62828,color:#000000
    classDef st fill:#bdbdbd,stroke:#616161,color:#000000
    class CE,CM,IM,GM,LM,VM,HM,EB,ISD,GD cls
    class CEC ctor
    class UPD,HIDE fn
    class RAY,HOLD,VIS ovr
    class IN,VS st
```

`CoreEngine::Update` သည် Step 46 ၏ `UpdateControls()` → `XRCamera::UpdateTrackedViews()` → `UpdateControllers()` အစဉ်အတိုင်း run သည်: actions → recenter → locomotion → eye world pose → pointing / selection → grasping → interaction state → visuals / haptics။ Core ထဲမှာ lock မရှိပါ (render thread တစ်ခုတည်း)။ ခြွင်းချက်မှာ UI thread နှင့် မျှသုံးသော `HmdCalibration` ဖြစ်သည်။

## $\color{red}{\text{Render Thread Frame Order}}$

[VRRenderLoop::RunFrame](../../openxr_ws/VRRobotics/app/VRRenderLoop.cc) သည် REFACTOR.md Section 7 ၏ frame အစဉ်ကို code ထဲမှာ တိုက်ရိုက်ပြသည်။ Step 46 မှာ camera render သည် `BeginXRFrame` ထဲက callback ဖြစ်ခဲ့သော်လည်း ယခု `BeginFrame` က view များကို ပြန်ပေးပြီး app က အစဉ်လိုက် ခေါ်သည်။

```mermaid
flowchart TD
    E["Render event"] --> D["Drain CommandQueue / PluginStateMachine"]
    D --> P["IXRDriver PollEvents"]
    P --> B["IXRDriver BeginFrame: xrWaitFrame / xrBeginFrame / xrSyncActions / xrLocateViews"]
    B --> SN["GazeboDriver BeginFrame: transport snapshot"]
    SN --> CO["CoreEngine Update"]
    CO --> R["GazeboCamera RenderTrackedViews: Ogre2"]
    R --> DB["Dashboard image upload"]
    DB --> EN["IXRDriver EndFrame: GL blit / xrEndFrame"]
    EN --> PB["GazeboDriver Flush: hold / release / pause / reset"]

    classDef step fill:#c8e6c9,stroke:#2e7d32,color:#000000
    classDef xr fill:#ce93d8,stroke:#6a1b9a,color:#000000
    classDef gl fill:#90caf9,stroke:#1565c0,color:#000000
    class E,D,SN,CO,PB step
    class P,B,EN xr
    class R,DB gl
```

## $\color{red}{\text{Thread စည်းမျဉ်း အကောင်အထည်}}$

| စည်းမျဉ်း | VRRobotics တွင် |
|---|---|
| OpenXR / Ogre2 / GL ကို render thread သာ | `VRRenderLoop` တစ်ခုတည်းက `IXRDriver`၊ `GazeboCamera`၊ `GazeboDriver` ကို ခေါ်သည် |
| UI → render ကို queue ဖြင့်သာ | atomic flag ၇ ခု → [CommandQueue](../../openxr_ws/VRRobotics/app/CommandQueue.hh)။ Recenter ပါ queue ဖြင့် (Step 46 မှာ UI thread က တိုက်ရိုက်ခေါ်ခဲ့) |
| render → UI ကို `Qt::QueuedConnection` | `PostStatus`၊ `PostMode` |
| Transport callback က snapshot သာ | `GazeboTransport::TakeSnapshot()` ကို frame တိုင်း တစ်ကြိမ်ဖတ် |
| Render thread မှာ blocking မလုပ် | Service request async၊ in-flight ကန့်သတ်၊ bindings file ကို UI thread မှာဖတ်ပြီး parsed ရလဒ်ကိုသာ ပို့ |
| Dashboard worker က CPU image သာ | `Dashboard` worker → `TakeImage()` → render thread upload |
| Core thread-agnostic | `vr_core` ထဲ lock မရှိ |

Shutdown order: `CommandQueue::Close()` → `IXRDriver::Shutdown()` (swapchain → quad → action space → view/local space → session → actions → instance) → dashboard worker join → gz-transport node နောက်ဆုံး destroy (member order)။

## $\color{red}{\text{Plugin State Machine}}$

[PluginStateMachine](../../openxr_ws/VRRobotics/app/PluginStateMachine.hh) က `sessionCreated_` နှင့် atomic flag များကို အစားထိုးသည်။

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> RuntimeChecked: CheckRuntime
    Idle --> SessionStarting: StartVR
    RuntimeChecked --> SessionStarting: StartVR
    SessionStarting --> Running: session READY
    Running --> SessionStarting: runtime pause
    SessionStarting --> Error: init failed
    Running --> Stopping: StopVR or failure
    SessionStarting --> Stopping: StopVR
    Stopping --> Idle: session destroyed
    Error --> Idle: StopVR
    Error --> SessionStarting: StartVR
```

`Error → SessionStarting` သည် REFACTOR diagram ထက် ပိုထည့်ထားခြင်းဖြစ်သည်။ Step 46 ကဲ့သို့ Stop မနှိပ်ဘဲ Start ပြန်နှိပ်နိုင်ရန်ဖြစ်သည်။

## $\color{red}{\text{Controller Mapping ၂ ဆင့် နှင့် Mode}}$

```mermaid
flowchart LR
    HW["Quest controller"] --> DP["devices/meta_quest_touch.yaml: OpenXR path"]
    DP --> AS["XRActionSet: logical input တစ်ခုစီ raw action"]
    AS --> IF["InputFrame"]
    IF --> CM["ControllerManager"]
    BD["bindings/default.yaml: global + modes"] --> CM
    MM["InteractionModeMachine"] --> CM
    CM --> AC["Action: select / grab / sprint / pause / recenter / reset_world / cycle_dashboard / cycle_mode / walk / turn"]

    classDef cls fill:#1565c0,stroke:#0d47a1,color:#ffffff
    classDef st fill:#bdbdbd,stroke:#616161,color:#000000
    classDef fn fill:#c8e6c9,stroke:#2e7d32,color:#000000
    class AS,CM,MM cls
    class DP,BD,IF st
    class HW,AC fn
```

- Hardware ပြောင်းလျှင် device profile သာ ပြောင်းရသည်။ Runtime system name (`xrGetSystemProperties`) နှင့် `system_match` ဖြင့် `devices/*.yaml` ကို ရွေးပြီး မကိုက်လျှင် `xr.device_profile` ကို သုံးသည်။ `expected_device` နှင့် မတူလျှင် warning ထုတ်သည်။
- Mode binding သည် တူညီသော input ရှိ global binding ကို အစားထိုးသည်။ `cycle_mode` ဖြင့် bindings ထဲက mode များကို လှည့်သည်။ လက်ရှိ mode ကို dashboard header နှင့် panel subtitle ဘေးမှာ ပြသည်။
- Default bindings သည် Step 46 `controls.conf` နှင့် အတူတူဖြစ်ကြောင်း [ConfigTest](../../openxr_ws/VRRobotics/tests/unit/ConfigTest.cc) က စစ်သည်။

## $\color{red}{\text{Interfaces}}$

| Interface | Implementation | တာဝန် |
|---|---|---|
| [ISimulatorDriver](../../openxr_ws/VRRobotics/interfaces/ISimulatorDriver.hh) | `GazeboDriver`၊ test `MockSimulatorDriver` | Raycast၊ entity pose၊ interactive check၊ hold / release / pause / reset၊ visuals |
| [IXRDriver](../../openxr_ws/VRRobotics/interfaces/IXRDriver.hh) | `OpenXRDriver` | Session၊ swapchain၊ BeginFrame / EndFrame၊ input၊ haptic၊ dashboard overlay |
| [IPlatform](../../openxr_ws/VRRobotics/interfaces/IPlatform.hh) | `LinuxPlatform` | OS detect၊ config dir၊ active runtime၊ GPU၊ `IGraphicsContext` (GLX)၊ `ISystemTelemetry` |
| [IGraphicsBackend](../../openxr_ws/VRRobotics/interfaces/IGraphicsBackend.hh) | `OpenGLBackend` | Texture blit / validate / RGBA upload |

Backend တစ်ခုစီ တစ်ခုတည်းသာရှိသဖြင့် Factory / DI framework မသုံးဘဲ constructor injection သာ သုံးထားသည် (REFACTOR.md Section 17)။

## $\color{red}{\text{စမ်းသပ်ရလဒ်}}$

```bash
cd "$(git rev-parse --show-toplevel)"
unset PYTHONPATH PYTHONHOME
(cd openxr_ws/VRRobotics/build && ctest --output-on-failure)
```

| Test | အမျိုးအစား | စစ်သည် |
|---|---|---|
| SelectionLogicTest၊ GrabLogicTest၊ ObjectGrabTest၊ LocomotionTest | unit | Step 46 test များ (namespace သာ ပြောင်း) |
| CoordinateTransformerTest | unit | OpenXR → FLU၊ controller mapping၊ yaw-only recenter |
| CoreEngineTest | unit | Mock simulator ဖြင့် hover / select / grab / release / tracking loss / haptic amplitude / ခလုတ် / sprint / mode / recenter |
| ConfigTest | unit | Shipped profile = built-in default၊ env override၊ bad value၊ bindings error၊ legacy `controls.conf`၊ requirements |
| PluginStateMachineTest | unit | State transition နှင့် CommandQueue |
| OpenXRDriverTest | integration | Step 46 swapchain test (fake runtime) အပြည့် + view conversion + camera failure |
| GazeboFrameTest | integration | Ogre2: controller pixel / pose၊ tracking loss၊ ray / highlight / grab |
| GazeboTransportTest၊ VRGrabSystemTest | integration | gz-transport contract၊ server plugin |
| TextureValidationTest၊ TextureRenderingDiagnostic | integration | GL validation / blit၊ stereo diagnostic |
| TelemetryTest၊ DashboardRendererTest | integration | Telemetry၊ dashboard image (mode pill ပါ) |
| GuiLayoutTest၊ CoordinatedRenderGuiTest | integration | QML layout၊ diagnostic / continuous / stop status flow |

ရလဒ်: **18/18 pass**။ `tools/doctor.sh` check အားလုံး OK (WiVRn flatpak GL runtime `nvidia-580-196-11` = kernel driver)။ `gz sim` ဖြင့် `vr_interaction.sdf` ကို ဖွင့်ရာ `GazeboOpenXR` နှင့် `VRGrab` plugin နှစ်ခုလုံး load ဖြစ်ပြီး ပိတ်ရာတွင် crash မရှိပါ။

## $\color{red}{\text{Step 46 နှင့် ကွာခြားချက်}}$

- `GZ_OPENXR_CONTROLS` မရှိလျှင် `$XDG_CONFIG_HOME/gazebo_openxr/controls.conf` ကို အလိုအလျောက် မရှာတော့ပါ။ `profiles/bindings/default.yaml`၊ `GZ_OPENXR_BINDINGS` သို့မဟုတ် `GZ_OPENXR_CONTROLS` ကို သုံးပါ။
- Hold / release / pause / reset ကို frame တစ်ခုတည်းအတွင်း `xrEndFrame` ပြီးမှ ပို့သည် (REFACTOR frame order)။
- OpenXR action များကို logical input တစ်ခုချင်းအလိုက် ဆောက်သည်။ Haptic action သည် လက်တစ်ဖက်တစ်ခု ဖြစ်သည်။
- `Begin total ms` ကို frame အစမှ submit အထိ (core + camera ပါ) တိုင်းသည်။ Step 46 ၏ `BeginXRFrame` + camera callback နှင့် အဓိပ္ပာယ်တူသည်။
- Wrong context status သည် `OpenXR session graphics context is not current` ဖြစ်လာသည် (GLX စာလုံး ဖြုတ်)။
- `IXRDriver::StatusMessage()` (X11 ၏ `Status` macro နှင့် မတိုက်စေရန်)။

## $\color{red}{\text{Object ရွေးမရခြင်း ပြင်ဆင်ချက်}}$

လက္ခဏာ: VR ထဲမှာ aim ray ပေါ်ပြီး trigger နှိပ်ရင် အဝါပြောင်းသော်လည်း object ပေါ် hover (အဝါ box) မဖြစ်၊ select / grab မရပါ။

အကြောင်းရင်း: gz-rendering 8 ၏ Ogre2 `RayQuery::ClosestPoint()` သည် hit distance ကို object ၏ scale ပါသော mesh local unit ဖြင့် ပြန်ပေးသည်။ ဥပမာ 0.15 m `red_box` ကို 0.925 m အကွာမှ ထိလျှင် `6.17` ဟု ပြသည် (0.925 / 0.15)။ ထို့ကြောင့် scale ကြီးသော `table` သည် ၎င်းပေါ်ရှိ object ငယ်များကို အမြဲ "အနီးဆုံး" အဖြစ် အနိုင်ယူပြီး table သည် grab မရသော static model ဖြစ်သဖြင့် hover မဖြစ်ပါ။ 1.5 m ထက်ဝေးသော object ငယ်များမှာလည်း 10 m ကန့်သတ်ချက်ကို ကျော်သွားသည်။ Step 46 ၏ `XRRaycast` ကို တူညီသော scene ဖြင့် စမ်းရာတွင် ရလဒ် အတူတူ ဖြစ်သည်။

ပြင်ဆင်ချက်: [GazeboRaycast.cc](../../openxr_ws/VRRobotics/simulators/gazebo_harmonic/gui/GazeboRaycast.cc) သည် top-level model တစ်ခုချင်း၏ `LocalBoundingBox()` + `WorldPose()` (oriented bounding box) ကို ray နှင့် slab method ဖြင့် metre ယူနစ်ဖြင့် တွက်သည်။ gz-sim က `gazebo-entity` tag ပေးထားသော visual များကိုသာ target အဖြစ်ယူပြီး GUI helper visual များကို ကျော်သည်။ `xr_` visual နှင့် ground plane စည်းမျဉ်း မပြောင်းပါ။

စစ်ဆေးချက်: `gz sim` GUI ထဲမှာ `vr_interaction.sdf` ဖြင့် `red_box`၊ `green_sphere`၊ `heavy_box` ကို အပေါ်မှ ချိန်ရာ object မှန်ကို ထိပြီး distance မှန်သည် (0.925 m → 0.9249)။ [GazeboFrameTest](../../openxr_ws/VRRobotics/tests/integration/GazeboFrameTest.cc) တွင် table ပေါ်ရှိ 0.15 m box ကို အပေါ်မှချိန်သည့် regression စစ်ချက် ထည့်ထားပြီး RayQuery အဟောင်းဖြင့် fail (`hover=table`)၊ ပြင်ပြီးနောက် pass ဖြစ်သည်။

## $\color{red}{\text{မပြီးသေးသည်များ}}$

- **Quest manual checklist နှင့် performance baseline** (REFACTOR.md Section 14: appHz ≈ 90 Hz၊ Camera CPU ≈ 3.1 ms၊ Begin total 7–8 ms) ကို headset ဖြင့် မစမ်းရသေးပါ။ Phase gate အပြည့်အတွက် headset ဖြင့် `[XRRuntime] Frame:` log ကို Step 46 နှင့် နှိုင်းယှဉ်ရန် လိုသည်။
- Phase 9: Teleport (`features.teleporting` ကို validator က warning ပေး၍ လျစ်လျူရှုသည်)။
- Phase 10: `platform/windows` (CMake က Linux မဟုတ်လျှင် ရပ်သည်)။
- Requirement တန်ဖိုးများသည် နမူနာသာ။ Project owner က သတ်မှတ်ရမည်။

References:
- [REFACTOR.md](../../openxr_ws/gz-harmonic/gazebo_openxr_step46_VR_Interaction/REFACTOR.md)
- [openxr_ws/VRRobotics/README.md](../../openxr_ws/VRRobotics/README.md)
- [46_VRObjectInteraction.md](./46_VRObjectInteraction.md)
