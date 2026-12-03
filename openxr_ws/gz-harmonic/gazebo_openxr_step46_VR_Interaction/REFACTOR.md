# $\color{#00c853}{\text{VR Interactive Robotics Simulation Environment — Refactoring Architecture}}$

လက်ရှိ VR Interactive Robotics Simulation Environment ကို Refactor လုပ်မယ်ဆိုရင် Code တွေကို File ခွဲရုံသက်သက် မဟုတ်ဘဲ Simulator၊ VR Hardware၊ Operating System၊ XR Runtime ပြောင်းသွားရင် Core Logic ကို ပြန်ရေးစရာမလိုတဲ့ **Modular Cross-platform Architecture** ဖြစ်သင့်ပါတယ်။

လက်ရှိ Gazebo Harmonic + OpenXR + WiVRn + Meta Quest 3S မှာ Stereo Rendering၊ Controller Mapping၊ Haptic Feedback၊ Object Grabbing နဲ့ Dashboard အပိုင်းတွေ အလုပ်လုပ်နေပြီဖြစ်တဲ့အတွက် Feature အသစ်တွေ ဆက်မထည့်ခင် Refactor လုပ်တာ သင့်တော်ပါတယ်။

### $\color{cyan}{\text{Project ရဲ့ လက်ရှိ ပုံစံ}}$

Architecture ကို ဆုံးဖြတ်ရာမှာ အောက်ပါ အချက် ၃ ချက်ကို အခြေခံရပါမယ်။

- **Standalone app မဟုတ်ပါ။** `GazeboOpenXR` က `gz::gui::Plugin` ဖြစ်ပြီး Gazebo GUI ထဲကို load လုပ်ခံရပါတယ်။ `main()` မရှိပါ။
- **VR Frame Loop ကို ကိုယ်တိုင် မပိုင်ပါ။** Gazebo GUI ရဲ့ `gz::gui::events::Render` event ရောက်တိုင်း `OnRender()` ကနေ မောင်းပါတယ်။ (GUI window vsync က `appHz` ကို 60 Hz မှာ ကန့်ခဲ့တာ ဒီကြောင့်ပါ။)
- **Process ၂ ခု ရှိပါတယ်။** GUI process (`GazeboOpenXR` plugin) နဲ့ Server process (`VRGrab` gz-sim System plugin) ကို gz-transport topic/service နဲ့ ချိတ်ထားပါတယ်။

## $\color{red}{\text{1. Recommended System Architecture}}$

```mermaid
flowchart TD
    A["GazeboOpenXR gz-gui Plugin: Composition Root"] --> P["Profile Manager: YAML"]
    A --> S["System Manager: OS Detection / Requirements"]
    P --> C["Core Engine"]
    S --> C
    C --> M["Controller / Interaction / Grasping / Locomotion / Visualization / Events"]
    M <--> SI["ISimulatorDriver"]
    M <--> XI["IXRDriver"]
    SI --> GG["Gazebo GUI side: Camera / Raycast / Visual"]
    SI --> GS["Gazebo Server side: VRGrab System"]
    GG <-. "gz-transport" .-> GS
    SI -. "Future (မှတ်ချက် ကြည့်ရန်)" .-> F["Isaac Sim / MuJoCo / Webots"]
    XI --> X["OpenXR Driver"]
    GG --> OS["Platform Abstraction Layer"]
    X --> OS
    OS --> L["Linux: GLX"]
    OS --> W["Windows: WGL"]

    classDef app fill:#1565c0,stroke:#0d47a1,color:#ffffff
    classDef cfg fill:#90caf9,stroke:#1565c0,color:#000000
    classDef core fill:#a5d6a7,stroke:#2e7d32,color:#000000
    classDef iface fill:#bdbdbd,stroke:#616161,color:#000000
    classDef sim fill:#ffcc80,stroke:#ef6c00,color:#000000
    classDef xr fill:#ce93d8,stroke:#6a1b9a,color:#000000
    classDef plat fill:#eeeeee,stroke:#616161,color:#000000
    classDef future fill:#ffffff,stroke:#9e9e9e,color:#757575,stroke-dasharray: 4 4
    class A app
    class P,S cfg
    class C,M core
    class SI,XI iface
    class GG,GS sim
    class X xr
    class OS,L,W plat
    class F future
```

| Layer | တာဝန် |
|---|---|
| Application | gz-gui plugin lifecycle၊ module တွေကို ချိတ်ဆက်ပေးခြင်း (Composition Root) |
| Configuration | Profile loading၊ validation၊ requirement check |
| Core | Controller, Interaction, Grasping, Locomotion, Teleporting |
| Simulator | Gazebo GUI side (camera, raycast, visual) နှင့် Server side (physics, VRGrab) |
| XR Hardware | VR tracking, input, haptic, XR rendering submission |
| Platform | OS-specific implementation (GL context, vsync, path, telemetry) |

## $\color{red}{\text{2. Recommended Project Directory Structure}}$

```text
VRRobotics/
├── app/                          # gz-gui plugin = Composition Root (main.cc မရှိ)
│   ├── GazeboOpenXRPlugin.cc
│   └── GazeboOpenXRPlugin.hh
├── config/                       # Configuration management
│   ├── Settings.cc               # env var + profile ကို တစ်နေရာတည်းမှာ စု
│   ├── ProfileLoader.cc
│   ├── ProfileValidator.cc
│   └── RequirementChecker.cc
├── core/                         # Platform/Simulator/Headset-independent logic
│   ├── controller/               # Action mapping, Interaction Mode
│   ├── interaction/
│   ├── grasping/
│   ├── locomotion/               # walk, turn, sprint, teleport, recenter
│   ├── tracking/                 # CoordinateTransformer, WorldAnchor, Calibration
│   ├── visualization/
│   ├── events/
│   └── types/                    # EntityId စသည်
├── interfaces/
│   ├── ISimulatorDriver.hh
│   ├── IXRDriver.hh
│   ├── IPlatform.hh
│   └── IGraphicsBackend.hh
├── simulators/
│   └── gazebo_harmonic/
│       ├── gui/                  # GUI process ထဲမှာ run
│       └── server/               # Server process ထဲမှာ run (VRGrab System)
├── xr/
│   ├── openxr/
│   └── devices/meta_quest/
├── platform/
│   ├── linux/
│   └── windows/
├── graphics/
│   └── opengl/                   # TextureBlit, TextureValidation
├── profiles/
│   ├── app.yaml
│   ├── requirements/
│   ├── devices/
│   └── bindings/
├── tools/
│   ├── doctor.sh                 # dependency / environment check
│   └── TextureRenderingDiagnostic.cc
├── tests/
│   ├── unit/
│   ├── integration/
│   └── mock/
├── CMakeLists.txt
└── README.md
```

> **မှတ်ချက်:** `graphics/vulkan/` နဲ့ `graphics/d3d11/` ကို အခုကတည်းက folder အလွတ် မဆောက်ထားဖို့ အကြံပြုပါတယ်။ Backend တကယ်ရေးမှ ထည့်ပါ။ (Section 8 ကို ကြည့်ပါ။)

CMake မှာ layer တစ်ခုစီကို static library (`vr_core`၊ `vr_xr`၊ `vr_platform`၊ `vr_gz_gui`၊ `vr_gz_server`) အဖြစ် ခွဲပါ။ `vr_core` က gz-rendering၊ OpenXR၊ Qt ကို link မလုပ်ဘဲ compile ဖြစ်ရပါမယ်။ ဒီလိုဆိုရင် dependency rule ကို compiler ကိုယ်တိုင် စစ်ပေးပါလိမ့်မယ်။

## $\color{red}{\text{3. Main Application — Plugin Lifecycle}}$

Main Application (gz-gui plugin) ထဲမှာ Business Logic တွေ မရှိသင့်ပါဘူး။ သက်ဆိုင်ရာ Module တွေကို ချိတ်ဆက်ပေးတဲ့ Composition Root တစ်ခုသာ ဖြစ်သင့်ပါတယ်။ Frame Loop ကို Gazebo ရဲ့ Render event က မောင်းတာဖြစ်လို့ Lifecycle က အောက်ပါအတိုင်း ဖြစ်ပါတယ်။

1. `LoadConfig()` — Profile load၊ OS detect၊ Profile validate
2. Requirement check (OS, SDK, Runtime, GPU, Graphics API, Simulator)
3. Platform Backend၊ Simulator Driver (GUI side)၊ Core Managers ကို ဆောက်ပြီး ချိတ်ဆက်ခြင်း
4. Render event filter install ခြင်း၊ GUI window handle (vsync ပိတ်ရန်) ပေးခြင်း
5. Render event တိုင်း — XR Driver initialize (GL context ရှိမှ)၊ Frame Loop တစ်ကြိမ် run
6. Stop / Plugin unload — XR session ပိတ်ခြင်း၊ worker thread join ခြင်း၊ resource cleanup

Requirement Checker မှာ Project Owner သတ်မှတ်ပေးမယ့် Requirements တွေကို Profile ကနေ ဖတ်ပြီး စစ်ဆေးသင့်ပါတယ်။ Source Code ထဲမှာ Ubuntu 22.04, Gazebo Harmonic စတာတွေ Hardcode မလုပ်ထားသင့်ပါဘူး။

## $\color{red}{\text{4. Simulator Module}}$

Gazebo Harmonic နဲ့ သက်ဆိုင်တဲ့ Code အားလုံးကို `simulators/gazebo_harmonic/` အောက်မှာ ထားပြီး **Process အလိုက် `gui/` နဲ့ `server/` ခွဲ** သင့်ပါတယ်။

```text
simulators/
└── gazebo_harmonic/
    ├── gui/                       # GazeboOpenXR plugin နဲ့အတူ GUI process ထဲမှာ run
    │   ├── GazeboDriver.cc
    │   ├── GazeboScene.cc
    │   ├── GazeboCamera.cc        # Stereo camera (Ogre2)
    │   ├── GazeboRaycast.cc       # Raycast, object selection
    │   ├── GazeboVisualization.cc # Controller visual, highlight, marker
    │   └── GazeboTransport.cc     # Topic, service client
    ├── server/                    # gz-sim server process ထဲမှာ run
    │   └── VRGrabSystem.cc        # Entity attachment, physics manipulation
    └── CMakeLists.txt
```

| Component | Process | Responsibility |
|---|---|---|
| GazeboDriver | GUI | Simulator lifecycle၊ scene ရှာခြင်း |
| GazeboScene | GUI | World, entity, model lookup |
| GazeboCamera | GUI | Stereo camera rendering |
| GazeboRaycast | GUI | Ray query, object selection |
| GazeboVisualization | GUI | Controller model, wireframe highlight, marker |
| GazeboTransport | GUI | Topic publish/subscribe, service request |
| VRGrabSystem | Server | Grab ထားတဲ့ model ကို physics ထဲမှာ ကိုင်ထားခြင်း |

### $\color{cyan}{\text{GUI နှင့် Server ကြား Transport Contract}}$

Process ၂ ခုကြား interface က topic/service နာမည်တွေပဲ ဖြစ်လို့ Contract အဖြစ် သတ်မှတ်ထားပြီး refactor လုပ်ရင်း မပြောင်းမိစေရပါ။

| Topic / Service | Message | ဦးတည်ရာ | အသုံး |
|---|---|---|---|
| `/xr/grab/hold` | `gz::msgs::Pose` | GUI → Server | Grab ထားတဲ့ model ရဲ့ target pose |
| `/xr/grab/release` | `gz::msgs::StringMsg` | GUI → Server | Model ကို လွှတ်ခြင်း |
| `/xr/grab/eligible` | `gz::msgs::StringMsg_V` | Server → GUI | Grab လုပ်လို့ရတဲ့ model စာရင်း |
| `/world/<world>/set_pose` | service | GUI → Server | Model pose သတ်မှတ်ခြင်း |
| `/world/<world>/control` | service | GUI → Server | Pause/Play၊ Reset World |
| `/world/<world>/stats` | `gz::msgs::WorldStatistics` | Server → GUI | Pause state၊ sim time |

ဒီ Module အပြင်ဘက်မှာ Gazebo-specific class တွေကို တတ်နိုင်သမျှ မသုံးသင့်ပါဘူး။ ဥပမာ Core ထဲမှာ `gz::sim::Entity` အစား ကိုယ်ပိုင် `EntityId` type တစ်ခု သတ်မှတ်ပြီး အသုံးပြုသင့်ပါတယ်။

## $\color{red}{\text{5. VR Hardware Module}}$

**Meta Quest 3S Driver နဲ့ OpenXR Driver ကို တစ်ခုတည်း မထားသင့်ပါဘူး။** Meta Quest 3S က Hardware ဖြစ်ပြီး OpenXR က Standard API ဖြစ်ပါတယ်။ WiVRn ကလည်း Runtime/Streaming System ဖြစ်ပါတယ်။ သုံးခုလုံး တာဝန်မတူပါဘူး။

```mermaid
flowchart TD
    C["Core Engine"] <--> I["IXRDriver"]
    I <--> X["OpenXR Backend: Session / Tracking / Input / Swapchain / Haptic"]
    X <--> W["WiVRn Runtime"]
    X <--> M["Meta PC Runtime"]
    X <--> S["SteamVR Runtime"]
    W <--> H["Supported VR Hardware"]
    M <--> H
    S <--> H

    classDef core fill:#a5d6a7,stroke:#2e7d32,color:#000000
    classDef iface fill:#bdbdbd,stroke:#616161,color:#000000
    classDef xr fill:#ce93d8,stroke:#6a1b9a,color:#000000
    classDef runtime fill:#90caf9,stroke:#1565c0,color:#000000
    classDef hw fill:#eeeeee,stroke:#616161,color:#000000
    class C core
    class I iface
    class X xr
    class W,M,S runtime
    class H hw
```

Runtime နှင့် Hardware တို့၏ ချိတ်ဆက်နိုင်မှုသည် Runtime Support ပေါ်တွင် မူတည်သည်။

```text
xr/
├── openxr/
│   ├── OpenXRDriver.cc
│   ├── XRInstance.cc
│   ├── XRSession.cc
│   ├── XRFrameLoop.cc
│   ├── XRTracking.cc
│   ├── XRActionSet.cc       # physical input တစ်ခုချင်းအတွက် raw action
│   ├── XRSwapchain.cc
│   ├── XRQuadLayer.cc       # Dashboard quad layer
│   └── XRHaptic.cc
└── devices/
    ├── meta_quest/
    │   ├── QuestCapabilities.cc
    │   └── QuestExtensions.cc
    ├── htc_vive/
    └── valve_index/
```

OpenXR Standard နဲ့ ရေးလို့ရတဲ့ Code တွေကို Hardware တစ်ခုစီအတွက် ထပ်ရေးဖို့ မလိုပါဘူး။ Hardware-specific Extension နဲ့ Capability တွေကိုသာ ခွဲထုတ်သင့်ပါတယ်။ ဘယ် device လဲဆိုတာကို `xrGetSystemProperties().systemName` နဲ့ `xrGetCurrentInteractionProfile` ကနေ runtime မှာ detect လုပ်ပြီး `profiles/devices/` ထဲက ဖိုင်ကို ရွေးပါ။

## $\color{red}{\text{6. Controller, Interaction, Grasping, Teleporting}}$

`Grasping` ကို VR Driver ထဲမှာလည်း ရေး၊ Simulator Driver ထဲမှာလည်း ရေးဆိုရင် နောက်ပိုင်း Logic တွေ ထပ်လာပါလိမ့်မယ်။ အစားထိုးအနေနဲ့ **Input → Action → Core Logic → Simulator Execution** ဆိုတဲ့ Architecture ကို သုံးသင့်ပါတယ်။

```mermaid
flowchart TD
    H["Hardware Controller: Trigger / Grip / Thumbstick / Pose"] --> X["XR Input Driver"]
    X --> C["Controller Manager: Normalize Input / Interaction Mode / Resolve Actions"]
    C --> I["Interaction Manager"]
    C --> G["Grasping Manager"]
    C --> L["Locomotion Manager"]
    C --> V["Visualization Manager"]
    I --> S["Simulator Interface"]
    G --> S
    L --> S
    V --> S
    S --> W["Gazebo Harmonic World"]

    classDef hw fill:#eeeeee,stroke:#616161,color:#000000
    classDef xr fill:#ce93d8,stroke:#6a1b9a,color:#000000
    classDef core fill:#a5d6a7,stroke:#2e7d32,color:#000000
    classDef iface fill:#bdbdbd,stroke:#616161,color:#000000
    classDef sim fill:#ffcc80,stroke:#ef6c00,color:#000000
    class H hw
    class X xr
    class C,I,G,L,V core
    class S iface
    class W sim
```

| Module | Responsibility |
|---|---|
| ControllerManager | Button, axis, pose, action mapping၊ Interaction Mode |
| InteractionManager | Ray pointing, selection, deselection |
| GraspingManager | Grab state, hold, release, grasping policy |
| LocomotionManager | Walking, turning, sprinting, teleporting, recenter |
| VisualizationManager | HUD, dashboard, controller visuals, selection highlights, mode indicator |
| HapticManager | Feedback policy |
| EventManager | Discrete action and state-change communication |

**Teleporting** က Hardware ကိစ္စ မဟုတ်ပါဘူး။ Teleport target တွက်တဲ့ logic က `core/locomotion/` မှာ ရှိပြီး World Anchor ရွှေ့တာကိုတော့ Simulator side က လုပ်ပါတယ်။

### $\color{cyan}{\text{Interaction Mode}}$

ခလုတ်အရေအတွက် ကန့်သတ်ချက်ရှိလို့ Mode (Navigate / Select / Grab / Teleport / Menu) အလိုက် binding ပြောင်းနိုင်ရပါမယ်။ လက်ရှိ Mode ကို VR ထဲမှာ Mode Indicator နဲ့ ပြရပါမယ်။ Mode state machine က `core/controller/` ထဲမှာ ရှိပါမယ်။

### $\color{cyan}{\text{Grip Action Workflow}}$

1. Meta Quest Controller: Grip Pressed
2. OpenXR Driver: Read Action State (render thread)
3. Controller Manager: Grab Action (လက်ရှိ Mode အရ)
4. Grasping Manager: Validate Target (eligible list ထဲ ပါမပါ)
5. Simulator Interface (GUI side): `/xr/grab/hold` publish — **asynchronous**၊ render thread ကို မစောင့်ခိုင်းရ
6. VRGrab System (Server process): Physics ထဲမှာ model ကို ကိုင်ထားခြင်း
7. Haptic Manager: Request Feedback
8. OpenXR Driver: Vibrate Controller

နောက် Hardware ပြောင်းသွားရင် Input Driver နဲ့ device profile ပဲ ပြောင်းမယ်။ Grasping Logic က အတူတူပဲ ဖြစ်နေပါမယ်။

## $\color{red}{\text{7. Thread Model}}$

Refactor လုပ်ရာမှာ အန္တရာယ် အများဆုံးက class ခွဲတာ မဟုတ်ဘဲ **ဘယ် code က ဘယ် thread မှာ run သလဲ** ဆိုတာ ပြောင်းသွားတာပါ။ OpenXR call၊ Ogre2 call၊ GL call တွေက GL context current ဖြစ်နေတဲ့ thread မှာပဲ အလုပ်လုပ်လို့ အောက်က ownership ကို refactor မလုပ်ခင် အတည်ပြုထားရပါမယ်။

### $\color{cyan}{\text{Thread များနှင့် တာဝန်}}$

| Thread | ဘယ်သူ ပိုင်သလဲ | ဘာ run သလဲ | ခွင့်မပြုတာ |
|---|---|---|---|
| Qt GUI main thread | Qt / gz-gui | `Q_INVOKABLE` (Start, Stop, Recenter, Calibration UI)၊ QML property update | OpenXR၊ Ogre2၊ GL call။ Command ကို queue ထဲ ထည့်ရုံပဲ |
| Render thread | gz-gui (`gz::gui::events::Render`) | XR Frame Loop အားလုံး၊ OpenXR session/swapchain/input/haptic၊ Ogre2 stereo render၊ GL blit၊ Core Managers update၊ Dashboard image upload | Blocking wait (service response၊ file I/O၊ mutex ကြာကြာ ကိုင်ခြင်း) |
| gz-transport callback threads | gz-transport | `/xr/grab/eligible`၊ `/world/<world>/stats` callback၊ service response | Core state ကို တိုက်ရိုက်ပြင်ခြင်း။ Snapshot / queue ထဲ ရေးရုံပဲ |
| Dashboard worker thread | `XRDashboard` | Telemetry စုခြင်း၊ RGBA dashboard image ဆွဲခြင်း | OpenXR quad swapchain ကို တိုက်ရိုက် upload လုပ်ခြင်း |
| gz-sim server thread (Server process) | gz-sim | `VRGrabSystem::PreUpdate`၊ physics | GUI process memory ကို မမြင်ရ။ Transport နဲ့ပဲ ဆက်သွယ် |

### $\color{cyan}{\text{Thread ownership diagram}}$

```mermaid
flowchart LR
    subgraph GUIP["GUI Process"]
        UI["Qt GUI main thread: Q_INVOKABLE / QML"]
        CQ["Command Queue"]
        RT["Render thread: XR Frame Loop / Ogre2 / GL / Core"]
        TS["Transport Snapshot: mutex"]
        TC["gz-transport callback threads"]
        DW["Dashboard worker thread"]
        DI["Dashboard Image Buffer: mutex"]
        ST["Status: Qt QueuedConnection"]
    end
    subgraph SRVP["Server Process"]
        GS["gz-sim thread: VRGrabSystem"]
    end

    UI -- "push Command" --> CQ
    CQ -- "drain per frame" --> RT
    TC -- "write" --> TS
    TS -- "read per frame" --> RT
    DW -- "write RGBA" --> DI
    DI -- "upload on render thread" --> RT
    RT -- "post status" --> ST
    ST --> UI
    RT -- "publish hold / release (async)" --> GS
    GS -- "eligible / stats" --> TC

    classDef cls fill:#1565c0,stroke:#0d47a1,color:#ffffff
    classDef data fill:#bdbdbd,stroke:#616161,color:#000000
    classDef srv fill:#ffcc80,stroke:#ef6c00,color:#000000
    class UI,RT,TC,DW cls
    class CQ,TS,DI,ST data
    class GS srv
```

### $\color{cyan}{\text{Thread စည်းမျဉ်းများ}}$

1. **OpenXR၊ Ogre2၊ GL call အားလုံးကို Render thread မှာပဲ ခေါ်ရမယ်။** `XRSession`၊ `XRSwapchain`၊ `XRQuadLayer`၊ `GazeboCamera`၊ `TextureBlit` တို့က Render thread သာ ပိုင်ပါတယ်။
2. **UI ကနေ Render thread ကို Command Queue နဲ့ပဲ ပို့ရမယ်။** လက်ရှိ `std::atomic<bool>` flag ၇ ခု (`checkRequested_`၊ `startRequested_` …) ကို `enum class Command` + thread-safe queue တစ်ခုနဲ့ အစားထိုးပါ။ Render thread က frame တိုင်း အစမှာ queue ကို drain လုပ်ပါ။
3. **Render thread ကနေ UI ကို `Qt::QueuedConnection` နဲ့ပဲ ပြန်ပို့ရမယ်** (`PostStatus` ပုံစံ)။ Render thread ကနေ QML property ကို တိုက်ရိုက် မပြင်ရ။
4. **Transport callback တွေက snapshot ကိုပဲ ရေးရမယ်။** Mutex ကို ခဏပဲ ကိုင်ပြီး copy ကူးပါ။ Render thread က frame တိုင်း snapshot ကို ဖတ်ပါ။ Callback ထဲကနေ Core Manager ကို တိုက်ရိုက် မခေါ်ရ။
5. **Render thread မှာ blocking မလုပ်ရ။** Service request (`set_pose`၊ `control`) ကို async ခေါ်ပြီး in-flight အရေအတွက်ကို ကန့်သတ်ပါ။ File I/O (calibration report၊ profile reload) ကို worker thread သို့မဟုတ် UI thread မှာ လုပ်ပါ။
6. **Dashboard worker thread က CPU image ကိုပဲ ထုတ်ရမယ်။** OpenXR quad swapchain upload ကို Render thread က လုပ်ပါ။
7. **Core Managers (`core/`) က thread-agnostic ဖြစ်ရမယ်။** Lock မပါဘဲ Render thread တစ်ခုတည်းကပဲ ခေါ်တယ်လို့ သတ်မှတ်ပါ။ ဒါမှ unit test ရေးရလွယ်ပါတယ်။

### $\color{cyan}{\text{Render thread ထဲက Frame Order}}$

```mermaid
flowchart TD
    E["Render event"] --> D["Drain Command Queue / State Machine update"]
    D --> P["xrPollEvent: session state"]
    P --> B["BeginXRFrame: xrWaitFrame / xrBeginFrame / locate views"]
    B --> IN["Input sync: xrSyncActions / controller poses"]
    IN --> SN["Read Transport Snapshot"]
    SN --> CO["Core update: Controller / Interaction / Grasping / Locomotion"]
    CO --> R["Ogre2 stereo render"]
    R --> CP["Swapchain copy: GL blit"]
    CP --> DB["Dashboard quad upload"]
    DB --> EN["EndXRFrame: xrEndFrame"]
    EN --> PB["Publish hold / release (async)"]

    classDef step fill:#a5d6a7,stroke:#2e7d32,color:#000000
    classDef xr fill:#ce93d8,stroke:#6a1b9a,color:#000000
    classDef gl fill:#90caf9,stroke:#1565c0,color:#000000
    class E,D,SN,CO,PB step
    class P,B,IN,EN xr
    class R,CP,DB gl
```

ဒီအစဉ်ကို refactor လုပ်ရင်း မပြောင်းမိစေရပါ။ အရင်က ကြုံခဲ့ရတဲ့ Ogre2 `PreRender / PostRender` Assertion Error မျိုး ပြန်မဖြစ်ဖို့ Ogre2 render ကို frame တစ်ခုမှာ တစ်ကြိမ်ပဲ၊ Render event ထဲမှာပဲ ခေါ်ရပါမယ်။

### $\color{cyan}{\text{Plugin State Machine}}$

Atomic flag တွေအစား State တစ်ခုတည်းကို Render thread က ပိုင်ပါတယ်။

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> RuntimeChecked: CheckRuntime
    Idle --> SessionStarting: StartVR
    RuntimeChecked --> SessionStarting: StartVR
    SessionStarting --> Running: session READY / swapchain OK
    SessionStarting --> Error: init failed
    Running --> Stopping: StopVR / runtime exit
    Stopping --> Idle: session destroyed
    Error --> Idle: StopVR
```

### $\color{cyan}{\text{Shutdown Order}}$

1. UI ကနေ Command အသစ် မလက်ခံတော့ခြင်း
2. Render thread ပေါ်မှာ `xrRequestExitSession` → session `STOPPING` → `xrEndSession`
3. Swapchain၊ quad layer၊ action set၊ session၊ instance ကို ပြောင်းပြန်အစဉ်နဲ့ destroy (RAII)
4. Dashboard worker thread ကို stop + join
5. gz-transport node ကို destroy (callback တွေ ရပ်သွားမှ)

## $\color{red}{\text{8. Linux and Windows Cross-platform Design}}$

`XRCamera.cc` နဲ့ `XRCameraWin.cc` ဆိုပြီး OS အလိုက် File တိုင်းကို Duplicate လုပ်တာ မသင့်တော်ပါဘူး။ `XRCamera` က `gz::rendering` (Ogre2) camera ကို သုံးတာဖြစ်လို့ **OS နဲ့ မဆိုင်ပါဘူး**။ ဒါကြောင့် `simulators/gazebo_harmonic/gui/GazeboCamera.cc` မှာ ထားရပါမယ်။ OS နဲ့ တကယ်ဆိုင်တာက GL context binding (GLX/WGL)၊ vsync၊ config path၊ system telemetry တွေပဲ ဖြစ်ပါတယ်။

```text
platform/
├── linux/
│   ├── LinuxPlatform.cc
│   ├── LinuxRuntimeDiscovery.cc
│   ├── LinuxGraphicsContext.cc    # GLX binding, glXSwapIntervalEXT
│   └── LinuxSystemTelemetry.cc    # /proc/stat
└── windows/
    ├── WindowsPlatform.cc
    ├── WindowsRuntimeDiscovery.cc
    ├── WindowsGraphicsContext.cc  # WGL binding, wglSwapIntervalEXT
    └── WindowsSystemTelemetry.cc

graphics/
└── opengl/
    ├── TextureBlit.cc
    └── TextureValidation.cc
```

ဘယ် platform ကို သုံးမလဲဆိုတာကို **Compile time** မှာ CMake ရဲ့ `if(WIN32)` / `if(UNIX)` နဲ့ ရွေးပါ။ Windows မှာ GLX code က compile ပင် မဖြစ်ပါဘူး။

| Component | Linux | Windows |
|---|---|---|
| OS Detection | Linux | Win32 |
| Runtime Discovery | `~/.config/openxr/1/active_runtime.json`, `XR_RUNTIME_JSON` | Registry |
| Graphics Context | GLX | WGL |
| Graphics API | Simulator render engine က ဆုံးဖြတ် (လက်ရှိ OpenGL) | Simulator render engine က ဆုံးဖြတ် |
| Dynamic Library | `.so` | `.dll` |
| Config Path | `$XDG_CONFIG_HOME` / `~/.config` | `%APPDATA%` |
| XR Camera Math | Shared | Shared |
| Controller Logic | Shared | Shared |
| Grasping Logic | Shared | Shared |
| Teleporting Logic | Shared | Shared |

**Graphics API ကို OS က ဆုံးဖြတ်တာ မဟုတ်သလို လွတ်လွတ်လပ်လပ် ရွေးလို့လည်း မရပါဘူး။** Stereo image ကို Ogre2 က GL texture အဖြစ် ထုတ်ပြီး OpenXR swapchain ထဲ GL blit နဲ့ ကူးတာဖြစ်လို့ Graphics API ကို **Simulator ရဲ့ render engine** က ဆုံးဖြတ်ပါတယ်။ Vulkan/D3D11 ကို ပြောင်းချင်ရင် render engine ကိုပါ ပြောင်းရပါမယ်။

> **မှတ်ချက်:** Gazebo Harmonic ရဲ့ Windows support က ကန့်သတ်ချက်ရှိပြီး experimental ဖြစ်နိုင်ပါတယ်။ `platform/windows/` ကို မရေးခင် gz-sim GUI + Ogre2 + OpenXR + WGL ကို Windows ပေါ်မှာ feasibility spike လုပ်ကြည့်ပါ။

## $\color{red}{\text{9. Profile Configuration System}}$

JSON ထက် YAML ကို အသုံးပြုဖို့ အကြံပြုပါတယ်။ လူကိုယ်တိုင် ပြင်ဆင်ရတာ ပိုလွယ်ပြီး Comment တွေလည်း ရေးထားနိုင်ပါတယ်။ YAML ကို ဖတ်ဖို့ `yaml-cpp` dependency ထပ်လိုပါတယ် (CMake `find_package(yaml-cpp)`၊ Windows မှာ vcpkg)။ Doctor script ထဲမှာလည်း စစ်ပါ။

### $\color{cyan}{\text{Profile ကို Compose လုပ်ခြင်း}}$

OS × Device × Simulator တွဲတိုင်းအတွက် Profile ဖိုင်တစ်ခုစီ (`linux_quest3s_gazebo.yaml`၊ `windows_quest3s_gazebo.yaml` …) ထားရင် ဖိုင်အရေအတွက် မြန်မြန် များလာပါမယ်။ အပိုင်းလိုက် ခွဲပြီး `app.yaml` ကနေ ပေါင်းပါ။

```text
profiles/
├── app.yaml                       # ဘာကို သုံးမလဲ ရွေးတဲ့ ဖိုင်
├── requirements/
│   ├── linux.yaml
│   └── windows.yaml
├── devices/
│   └── meta_quest_touch.yaml      # OpenXR path → logical input
└── bindings/
    └── default.yaml               # logical input → action (Mode အလိုက်)
```

Settings ဖတ်တဲ့ အစဉ်: **Default (code) → Profile file → Environment variable override**။ လက်ရှိ `GZ_OPENXR_*` env var တွေကို `config/Settings` တစ်နေရာတည်းမှာ စုပြီး start ချိန်မှာ log တစ်ခါ ထုတ်ပါ။

### $\color{cyan}{\text{profiles/app.yaml}}$

```yaml
profile:
  name: quest3s_gazebo
  version: 1
platform:
  os: auto                    # detect လုပ်ပြီး requirements/<os>.yaml ကို ဖတ်
simulator:
  backend: gazebo_harmonic
xr:
  backend: openxr
  device: auto                # systemName / interaction profile ကနေ detect
  expected_device: meta_quest_3s
  device_profile: devices/meta_quest_touch.yaml
  bindings: bindings/default.yaml
graphics:
  stereo: true
  render_scale: 1.0
  fov_overscan: 0.15
  msaa: 4
  refresh_hz: 90
  vsync: false
features:
  controller: true
  interaction: true
  grasping: true
  teleporting: true
  locomotion: true
  haptic: true
  dashboard: true
locomotion:
  walk_speed: 1.0
  sprint_multiplier: 2.5
  turn_rate_deg: 90
interaction:
  ray_distance: 10.0
visualization:
  dashboard_mode: wrist       # wrist | hud | off
  selection_color: green
logging:
  level: info
```

### $\color{cyan}{\text{profiles/requirements/linux.yaml}}$

```yaml
# တန်ဖိုးများသည် နမူနာသာ။ Project Owner က သတ်မှတ်ရမည်။
os:
  name: ubuntu
  min_version: "22.04"
openxr:
  loader_min_version: "1.0"
  runtime: wivrn
simulator:
  gz_sim: "8"
gpu:
  vendor: nvidia
  check_flatpak_gl_matches_driver: true
```

### $\color{cyan}{\text{Controller Mapping ကို ၂ ဆင့် ခွဲခြင်း}}$

`button_a`၊ `button_x` ဆိုတဲ့ နာမည်တွေက Quest နာမည်တွေ ဖြစ်လို့ mapping ဖိုင်တစ်ခုတည်းနဲ့ Hardware-independent မဖြစ်ပါဘူး။ **Device profile** (physical → logical) နဲ့ **Bindings** (logical → action) ဆိုပြီး ခွဲပါ။ Hardware ပြောင်းရင် Device profile ပဲ ပြောင်းရပါမယ်။

`profiles/devices/meta_quest_touch.yaml`

```yaml
interaction_profile: /interaction_profiles/oculus/touch_controller
inputs:
  trigger_left:   /user/hand/left/input/trigger/value
  trigger_right:  /user/hand/right/input/trigger/value
  grip_left:      /user/hand/left/input/squeeze/value
  grip_right:     /user/hand/right/input/squeeze/value
  primary_left:   /user/hand/left/input/x/click      # X
  secondary_left: /user/hand/left/input/y/click      # Y
  primary_right:  /user/hand/right/input/a/click     # A
  secondary_right: /user/hand/right/input/b/click    # B
  stick_left:     /user/hand/left/input/thumbstick
  stick_right:    /user/hand/right/input/thumbstick
  stick_click_left:  /user/hand/left/input/thumbstick/click
  stick_click_right: /user/hand/right/input/thumbstick/click
haptics:
  left:  /user/hand/left/output/haptic
  right: /user/hand/right/output/haptic
```

`profiles/bindings/default.yaml` (လက်ရှိ `controls.conf` နဲ့ ညီအောင်)

```yaml
default_mode: navigate
global:                        # Mode မရွေး အမြဲ အလုပ်လုပ်
  stick_left: walk
  stick_right: turn            # yaw (vertical move မဟုတ်)
  primary_right: pause         # A
  secondary_right: recenter    # B
  primary_left: cycle_dashboard  # X
  secondary_left: reset_world    # Y
modes:
  navigate:
    trigger_right: select
    trigger_left: sprint
    grip_left: grab
    grip_right: grab
  # teleport, menu စသည် Mode အသစ်များကို ဒီမှာ ထည့်
```

- လက်ရှိ design မှာ OpenXR action တွေကို physical input အလိုက် raw ချိတ်ပြီး Action mapping ကို app က လုပ်ပါတယ်။ ဒီပုံစံကို ဆက်ထိန်းရင် Bindings ပြောင်းတဲ့အခါ **XR session ပြန်စစရာ မလိုဘဲ hot-reload** လုပ်လို့ရပါတယ်။ Device profile (OpenXR suggested bindings) ပြောင်းမှသာ session ပြန်စရပါမယ်။
- လက်ရှိ `config/controls.conf` ကို တစ်ကြိမ် migrate လုပ်မလား (converter script)၊ ဒါမှမဟုတ် အချိန်အတိုင်းအတာ တစ်ခုအထိ ၂ မျိုးလုံး ဖတ်ပေးမလားဆိုတာ Phase 3 မှာ ဆုံးဖြတ်ပါ။

## $\color{red}{\text{10. Automatic Backend Selection}}$

Application က YAML ထဲမှာ ရေးထားတဲ့ OS ကို အမှန်လို့ ယူဆတာမျိုး မလုပ်သင့်ပါဘူး။ လက်ရှိ System ကို Detect လုပ်ပြီး Profile နဲ့ ကိုက်ညီမှုရှိမရှိ စစ်ဆေးသင့်ပါတယ်။

```mermaid
flowchart TD
    A["Load Profile"] --> B["Detect Actual OS"]
    B --> C{"Profile Compatible?"}
    C -- "No" --> E["Report Error / Stop Startup"]
    C -- "Yes" --> D["Select Platform Backend (compile time)"]
    D --> L["Linux Backend"]
    D --> W["Windows Backend"]
    L --> I["Initialize Selected Drivers"]
    W --> I

    classDef step fill:#a5d6a7,stroke:#2e7d32,color:#000000
    classDef err fill:#ef9a9a,stroke:#c62828,color:#000000
    classDef plat fill:#eeeeee,stroke:#616161,color:#000000
    class A,B,C,D,I step
    class E err
    class L,W plat
```

| Design Pattern | အသုံးပြုမည့်နေရာ |
|---|---|
| Factory | Simulator, XR, Platform Backend ရွေးချယ်ခြင်း |
| Adapter | Gazebo, OpenXR API များကို Core Interface နှင့် ချိတ်ဆက်ခြင်း |
| Strategy | Grasping, locomotion, teleporting algorithms |
| Observer | Controller events, dashboard updates |
| Dependency Injection | Core Managers နှင့် Driver များ ချိတ်ဆက်ခြင်း (constructor injection) |
| RAII | XR Session, Swapchain, Graphics resource cleanup |
| State Machine | Plugin lifecycle (Section 7)၊ Interaction Mode |

YAML က Runtime Configuration ကို ရွေးချယ်ပေးနိုင်ပေမဲ့ Linux အတွက် Compile လုပ်ထားတဲ့ Binary ကို Windows မှာ Run နိုင်အောင် မလုပ်ပေးနိုင်ပါဘူး။ OS-specific Build ကို CMake ကနေ စီမံရပါမယ်။

## $\color{red}{\text{11. Coordinate System and Frame Synchronization}}$

```text
core/
├── tracking/
│   ├── CoordinateTransformer.cc   # လက်ရှိ XRPoseConverter ကို ဆက်ချဲ့
│   ├── WorldAnchor.cc
│   ├── TrackingOrigin.cc
│   └── HmdCalibration.cc          # လက်ရှိ QuestCalibration
└── timing/
    ├── FrameCoordinator.cc
    └── SimulationClock.cc
```

OpenXR Coordinate System နဲ့ Gazebo Coordinate System မတူတာကြောင့် Conversion တွေကို Controller၊ Camera၊ Grasping တစ်နေရာစီမှာ ရေးမထားသင့်ပါဘူး။ `CoordinateTransformer` တစ်ခုတည်းက စီမံပေးသင့်ပါတယ်။

Math type (Pose, Vector3, Quaternion) အတွက် `gz::math` ကို Core ထဲမှာ vocabulary type အဖြစ် ဆက်သုံးပါ။ gz-math က simulator မဟုတ်ဘဲ standalone library ဖြစ်ပြီး Windows မှာလည်း ရပါတယ်။

Frame order နဲ့ thread ownership ကို Section 7 မှာ ကြည့်ပါ။

## $\color{red}{\text{12. Requirement Checker and Doctor Script}}$

တခြားစက်မှာ run ရင် dependency ပြဿနာ မဖြစ်အောင် `tools/doctor.sh` ထားပါ။ App ထဲက `RequirementChecker` နဲ့ script ၂ ခုလုံးက `profiles/requirements/<os>.yaml` ဖိုင်တစ်ခုတည်းကိုပဲ ဖတ်ရပါမယ်။

Doctor script စစ်ရမယ့် အစဉ်:

1. OS / distro version
2. GPU driver version (`/proc/driver/nvidia/version`)
3. OpenXR loader
4. Active runtime (`~/.config/openxr/1/active_runtime.json`)
5. WiVRn server run နေမနေ
6. **WiVRn flatpak GL runtime (`org.freedesktop.Platform.GL.nvidia-<version>`) က kernel driver version နဲ့ ကိုက်မကိုက်** — မကိုက်ရင် WiVRn က `MesaLlvmpipe` ကို ပြောင်းသုံးသွားပြီး `OpenGL error 0x505` ဖြစ်ပါတယ်
7. gz-sim8၊ gz-gui8၊ gz-rendering8၊ Qt5၊ CMake၊ yaml-cpp
8. Build → ctest → launch

```bash
# Doctor (planned) — repo root မှ run ရန်
cd "$(git rev-parse --show-toplevel)"
unset PYTHONPATH PYTHONHOME
./openxr_ws/gz-harmonic/<refactor_step>/tools/doctor.sh
```

## $\color{red}{\text{13. Current File to Target Module Mapping}}$

Phase 1 Audit ရဲ့ အစအဖြစ် လက်ရှိ Step 46 file တွေကို Target module နဲ့ တွဲထားပါတယ်။

| Target | လက်ရှိ files |
|---|---|
| `app/` | `GazeboOpenXR` (Composition root ပဲ ကျန်အောင် ချုံ့) |
| `config/` | `XRControls` ရဲ့ parser အပိုင်း၊ code အနှံ့က `GZ_OPENXR_*` env var ဖတ်တဲ့ နေရာများ |
| `core/controller/` | `XRControls` (action mapping) |
| `core/interaction/` | `XRSelectionLogic`, `XRInteractionState`, `XRInteractionManager` (logic အပိုင်း) |
| `core/grasping/` | `XRGrabLogic`, `XRObjectGrab`, `XRObjectTransform` |
| `core/locomotion/` | `XRLocomotion`, `XRCamera::ApplyLocomotion` |
| `core/tracking/` | `XRPoseConverter`, `XRControllerMapper`, `QuestCalibration` (→ `HmdCalibration`) |
| `xr/openxr/` | `XRRuntime` (→ Instance / Session / Swapchain / FrameLoop / FrameStats ခွဲ), `XRInput` (→ ActionSet / Haptic), `XRQuadLayer` |
| `platform/linux/` | `XRRuntime` ထဲက GLX binding နဲ့ `DisableVsync`, `SystemTelemetry` (`/proc/stat`), XDG config path |
| `graphics/opengl/` | `TextureBlit`, `TextureValidation` |
| `simulators/gazebo_harmonic/gui/` | `XRCamera` (stereo ပိုင်းပဲ), `XRRaycast`, `XRControllerRenderer`, `XRWorldBridge`, `RobotTelemetrySource` |
| `simulators/gazebo_harmonic/server/` | `VRGrabSystem` |
| `core/visualization/` (Qt) | `XRDashboard`, `DashboardRenderer` (`QImage` သုံးလို့ Qt dependency ရှိ) |
| `tools/` | `TextureRenderingDiagnostic` |

## $\color{red}{\text{14. Regression Baseline}}$

Phase တိုင်း ပြီးရင် ဒီ baseline နဲ့ တိုက်စစ်ပါ။ ဂဏန်းတွေက `history.md` ထဲက Step 43 တိုင်းတာချက်များ ဖြစ်ပါတယ်။

| Metric | Baseline |
|---|---|
| `appHz` | ≈ 90 Hz (vsync ပိတ်ထားချိန်) |
| Camera CPU | ≈ 3.1 ms |
| Begin total | 7–8 ms (90 Hz budget 11.1 ms အတွင်း) |
| ctest | အားလုံး pass |

Quest manual checklist:

- [ ] Gazebo world ကို stereo နဲ့ မြင်ရ
- [ ] Right/Left controller model နဲ့ aim ray ပေါ်
- [ ] Ray က object ပေါ်ကျရင် highlight ပေါ်ပြီး haptic vibrate ဖြစ်
- [ ] Select (trigger) လုပ်ရင် highlight အစိမ်းရောင် ပြောင်း
- [ ] Grab / move / release အလုပ်လုပ်
- [ ] A: Pause/Play၊ B: Recenter၊ X: Dashboard cycle၊ Y: Reset World
- [ ] Left stick walk၊ Right stick turn၊ Left trigger sprint
- [ ] StopVR / Gazebo ပိတ်ရင် crash မဖြစ်

## $\color{red}{\text{15. Refactoring Roadmap}}$

Project တစ်ခုလုံးကို တစ်ခါတည်း ပြန်ရေးတာထက် Incremental Refactoring လုပ်သင့်ပါတယ်။ Repo convention အတိုင်း Step 46 ကို baseline အဖြစ် မထိဘဲ Folder အသစ် (ဥပမာ `gazebo_openxr_step47_Refactor/`) မှာ လုပ်ပါ။ Risk နည်းတဲ့ အပိုင်းကနေ စပြီး Interface တွေကို code ခွဲထုတ်ပြီးမှ ထုတ်ပါ (**Extract → Interface**)။

- [ ] **Phase 1 — Architecture Audit and Baseline:** Section 13 mapping ကို အတည်ပြု၊ Section 7 thread ownership ကို အတည်ပြု၊ Section 14 baseline တိုင်း
- [ ] **Phase 2 — Core Extract:** Test ရှိပြီးသား pure logic (`XRControls`, `XRSelectionLogic`, `XRGrabLogic`, `XRLocomotion` …) ကို `vr_core` static lib အဖြစ် ခွဲ
- [ ] **Phase 3 — Configuration System:** `Settings`၊ YAML Profile၊ Requirement Checker၊ OS Detection၊ `tools/doctor.sh`၊ `controls.conf` migration
- [ ] **Phase 4 — Platform Abstraction:** GLX၊ vsync၊ telemetry၊ path ကို `platform/linux/` ထဲ ခွဲ
- [ ] **Phase 5 — OpenXR Refactoring:** `XRRuntime` ကို Instance, Session, Swapchain, FrameLoop, Input, Haptic ခွဲ
- [ ] **Phase 6 — Simulator and Thread Refactoring:** `XRCamera` ခွဲ၊ `gui/` နဲ့ `server/` ခွဲ၊ Command Queue + State Machine (Section 7)
- [ ] **Phase 7 — Common Interfaces:** ခွဲထုတ်ပြီးသား code ကနေ `ISimulatorDriver`, `IXRDriver`, `IPlatform`, `IGraphicsBackend` ထုတ်
- [ ] **Phase 8 — Device Profile and Interaction Mode:** ၂ ဆင့် binding၊ Mode state machine၊ Mode Indicator
- [ ] **Phase 9 — New Features:** Teleporting စသည်
- [ ] **Phase 10 — Cross-platform Expansion:** Windows feasibility spike → Windows build၊ Additional Hardware/Runtime Support

**Phase တိုင်း၏ Gate:** ctest pass + Section 14 baseline ထက် မကျ + Quest manual checklist pass။

## $\color{red}{\text{16. Target Architecture}}$

| Category | Current | Future |
|---|---|---|
| OS | Ubuntu 22.04 | Windows, Other Linux |
| Simulator | Gazebo Harmonic | Isaac Sim, MuJoCo, Webots (မှတ်ချက် ကြည့်ရန်) |
| Hardware | Meta Quest 3S | Vive, Pico, Valve Index |
| XR Runtime | WiVRn | Meta PC, SteamVR |
| Graphics | OpenGL | Simulator render engine အလိုက် |
| Configuration | `controls.conf` + env vars | YAML Profiles (compose) |
| Controller | Quest Mapping | Device profile + Mode-based Action Mapping |
| Threading | Atomic flags | Command Queue + State Machine |
| Core Logic | Existing implementation | Hardware-independent |

### $\color{cyan}{\text{Architecture Principles}}$

- **Core Engine must not depend on a specific simulator.**
- **Core Engine must not depend on a specific VR headset.**
- **Core Engine must not depend on a specific operating system.**
- **OpenXR, Ogre2 and GL calls are owned by the render thread only.**

လက်ရှိ Project အတွက်တော့ **Modular Monolith + Interface-based Backend Architecture** ကို အကြံပြုပါတယ်။ Microservices သို့မဟုတ် Dynamic Plugin Loading System အထိ အခုကတည်းက ရှုပ်ထွေးအောင် မလုပ်သေးသင့်ပါဘူး။

## $\color{red}{\text{17. Over-engineering မှတ်ချက်များ}}$

အောက်ပါအချက်တွေကို Architecture ထဲမှာ ထားထားပေမဲ့ **တကယ်လိုမှ** အကောင်အထည်ဖော်ဖို့ မှတ်ချက်အဖြစ် ထားပါတယ်။

| အချက် | မှတ်ချက် |
|---|---|
| Isaac Sim / MuJoCo / Webots backend | Isaac Sim က ကိုယ်ပိုင် renderer (RTX/Vulkan) နဲ့ XR extension ရှိပြီးသားဖြစ်လို့ ဒီ GL-blit pipeline ထဲ တိုက်ရိုက် မဝင်နိုင်ပါ။ `ISimulatorDriver` ကို interaction အဆင့် (raycast result, set pose, pause, reset) လောက်ပဲ abstract လုပ်ထားပါ |
| `graphics/vulkan/`, `graphics/d3d11/` | Render engine ပြောင်းမှ လိုပါမယ်။ Folder အလွတ် ကြိုမဆောက်ပါနဲ့ |
| ကိုယ်ပိုင် `core/math` | `gz::math` နဲ့ ထပ်နေပါမယ်။ လက်ရှိ core logic က သုံးပြီးသားဖြစ်လို့ ဆက်သုံးပါ |
| OS အလိုက် Profile ဖိုင် | Combination တွေ ပေါက်ကွဲပါမယ်။ Section 9 ရဲ့ compose ပုံစံ သုံးပါ |
| Factory + DI framework | Backend တစ်ခုတည်း ရှိနေချိန်မှာ constructor injection လောက်နဲ့ လုံလောက်ပါတယ်။ Backend ၂ ခု ရှိလာမှ Factory ထည့်ပါ |
| Interface ကို ကြိုရေးခြင်း | Code ထဲက တကယ်လိုတာနဲ့ မကိုက်တဲ့ interface တွေ ဖြစ်လာနိုင်လို့ Extract ပြီးမှ ထုတ်ပါ (Phase 7) |

## $\color{red}{\text{18. Limitations and Next Step}}$

- Section 13 mapping နဲ့ Section 7 thread model က Step 46 code အပေါ် အခြေခံထားပေမဲ့ Phase 1 မှာ တစ်ခါ ထပ်အတည်ပြုရပါမယ်။
- YAML Requirements တန်ဖိုးများသည် နမူနာသာဖြစ်ပြီး အမှန်တကယ်အသုံးပြုမည့် Requirements ကို Project Owner က သတ်မှတ်ရမည်။
- Windows မှာ Gazebo Harmonic၊ Graphics Backend နဲ့ OpenXR Runtime တို့ အမှန်တကယ် အလုပ်လုပ်နိုင်မှုကို သီးခြား Validate လုပ်ရပါမယ်။

**အခုချက်ချင်း စသင့်တာက Phase 1: Architecture Audit and Baseline ဖြစ်ပါတယ်။** ပြီးရင် Risk အနည်းဆုံးဖြစ်တဲ့ Phase 2: Core Extract ကနေ code ပြင်တာကို စပါ။
