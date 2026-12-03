# $\color{#00c853}{\text{VRRobotics}}$

[gazebo_openxr_step46_VR_Interaction](../gz-harmonic/gazebo_openxr_step46_VR_Interaction) ကို [REFACTOR.md](../gz-harmonic/gazebo_openxr_step46_VR_Interaction/REFACTOR.md) Phase 1–8 အတိုင်း **Modular Monolith + Interface-based Backend** ပုံစံဖြင့် ပြန်ဖွဲ့ထားသော project ဖြစ်သည်။ Step 46 ကို မပြင်ပါ။ Quest ပေါ်က အပြုအမူ (stereo၊ controller၊ select/grab၊ haptic၊ dashboard၊ ခလုတ်များ) မပြောင်းပါ။

အသေးစိတ် refactor မှတ်တမ်း: [readme/gz-harmonic/47_VRRobotics_Refactor.md](../../readme/gz-harmonic/47_VRRobotics_Refactor.md)

## $\color{red}{\text{Directory ဖွဲ့စည်းပုံ}}$

```text
openxr_ws/VRRobotics/
├── app/                        gz-gui plugin = Composition Root (main မရှိ)
│   ├── GazeboOpenXRPlugin.*    Q_INVOKABLE -> CommandQueue, status/mode -> QML
│   ├── VRRenderLoop.*          Render thread frame loop
│   ├── CommandQueue.hh         UI -> render thread
│   ├── PluginStateMachine.hh   Idle / RuntimeChecked / SessionStarting / Running / Stopping / Error
│   └── qml/GazeboOpenXR.qml
├── config/                     Settings၊ ProfileLoader (YAML)၊ ProfileValidator၊ RequirementChecker၊ LegacyControlsConf
├── core/                       Simulator / headset / OS မမှီခိုသော logic (gz-math သာ)
│   ├── CoreEngine.*            frame တစ်ခုစာ manager များ ပေါင်းခေါ်
│   ├── controller/             Action၊ BindingSet၊ InteractionMode၊ ControllerManager
│   ├── interaction/            InteractionManager၊ SelectionLogic၊ InteractionState
│   ├── grasping/               GraspingManager၊ GrabLogic၊ ObjectGrab၊ ObjectTransform
│   ├── locomotion/             LocomotionManager၊ Locomotion (walk / turn / sprint)
│   ├── tracking/               CoordinateTransformer၊ ControllerMapper၊ TrackingOrigin၊ WorldAnchor၊ HmdCalibration
│   ├── haptics/                HapticManager (feedback policy)
│   ├── events/                 EventBus (Observer)
│   ├── timing/                 FrameCoordinator၊ SimulationClock
│   ├── visualization/          VisualizationManager၊ VisualizationState
│   │   └── dashboard/          Dashboard worker၊ DashboardRenderer (Qt သုံးသဖြင့် vr_dashboard သီးခြား)
│   └── types/                  EntityId၊ InputFrame၊ EyeView၊ DeviceProfile၊ Telemetry
├── interfaces/                 ISimulatorDriver၊ IXRDriver၊ IPlatform (+IGraphicsContext)၊ IGraphicsBackend
├── simulators/gazebo_harmonic/
│   ├── gui/                    GazeboDriver၊ GazeboScene၊ GazeboCamera၊ GazeboRaycast၊ GazeboVisualization၊ GazeboTransport
│   ├── server/                 VRGrabSystem (gz-sim server plugin)
│   ├── config/gui.config
│   └── worlds/vr_interaction.sdf
├── xr/
│   ├── openxr/                 OpenXRDriver၊ XRInstance၊ XRSession၊ XRSwapchain၊ XRFrameLoop၊ XRActionSet၊ XRHaptic၊ XRQuadLayer
│   └── devices/meta_quest/     QuestCapabilities၊ QuestExtensions
├── platform/linux/             LinuxPlatform၊ LinuxRuntimeDiscovery၊ LinuxGraphicsContext (GLX)၊ LinuxSystemTelemetry
├── graphics/opengl/            OpenGLBackend၊ TextureBlit၊ TextureValidation
├── profiles/                   app.yaml၊ requirements/linux.yaml၊ devices/meta_quest_touch.yaml၊ bindings/default.yaml
├── tools/                      doctor.sh၊ build_deb.sh၊ vrrobotics-sim၊ TextureRenderingDiagnostic.cc
└── tests/                      unit/၊ integration/၊ mock/၊ data/
```

## $\color{red}{\text{Library နှင့် Dependency}}$

CMake static library တစ်ခုစီက layer တစ်ခုဖြစ်ပြီး dependency rule ကို compiler က စစ်ပေးသည်။ ဥပမာ `vr_core` သည် gz-math ကိုသာ link လုပ်သဖြင့် OpenXR၊ gz-rendering၊ Qt header ပါလာလျှင် compile မဖြစ်ပါ။

| Library | Source | Link လုပ်သည် |
|---|---|---|
| `vr_core` | [core/](./core) | gz-math |
| `vr_config` | [config/](./config) | vr_core၊ yaml-cpp |
| `vr_dashboard` | [core/visualization/dashboard/](./core/visualization/dashboard) | vr_core၊ Qt5::Gui |
| `vr_platform` | [platform/linux/](./platform/linux) | vr_core၊ GL/GLX/X11 (Linux သာ) |
| `vr_graphics_gl` | [graphics/opengl/](./graphics/opengl) | OpenGL (GLX/WGL မပါ) |
| `vr_xr` | [xr/](./xr) | vr_core၊ OpenXR loader (GL/X11 မပါ) |
| `vr_gz_gui` | [simulators/gazebo_harmonic/gui/](./simulators/gazebo_harmonic/gui) | vr_core၊ gz-rendering၊ gz-transport |
| `VRGrab` (shared) | [simulators/gazebo_harmonic/server/](./simulators/gazebo_harmonic/server) | gz-sim |
| `GazeboOpenXR` (shared) | [app/](./app) | အထက်ပါ အားလုံး၊ gz-gui၊ Qt |

```mermaid
flowchart TD
    APP["GazeboOpenXR plugin: app/"]
    CFG["vr_config"]
    CORE["vr_core"]
    DASH["vr_dashboard"]
    XR["vr_xr"]
    PLAT["vr_platform"]
    GFX["vr_graphics_gl"]
    GZ["vr_gz_gui"]
    SRV["VRGrab server plugin"]
    IF["interfaces: ISimulatorDriver / IXRDriver / IPlatform / IGraphicsBackend"]
    APP --> CFG
    APP --> CORE
    APP --> DASH
    APP --> XR
    APP --> PLAT
    APP --> GFX
    APP --> GZ
    CFG --> CORE
    DASH --> CORE
    XR --> CORE
    PLAT --> CORE
    GZ --> CORE
    CORE -.-> IF
    XR -.-> IF
    PLAT -.-> IF
    GFX -.-> IF
    GZ -.-> IF
    GZ <-. "gz-transport" .-> SRV

    classDef cls fill:#1565c0,stroke:#0d47a1,color:#ffffff
    classDef iface fill:#bdbdbd,stroke:#616161,color:#000000
    class APP,CFG,CORE,DASH,XR,PLAT,GFX,GZ,SRV cls
    class IF iface
```

## $\color{red}{\text{Build နှင့် Test}}$

```bash
cd "$(git rev-parse --show-toplevel)"
unset PYTHONPATH PYTHONHOME
cmake -S openxr_ws/VRRobotics -B openxr_ws/VRRobotics/build -DCMAKE_BUILD_TYPE=Release
cmake --build openxr_ws/VRRobotics/build -j"$(nproc)"
```

```bash
cd "$(git rev-parse --show-toplevel)"
unset PYTHONPATH PYTHONHOME
(cd openxr_ws/VRRobotics/build && ctest --output-on-failure)
```

Test ၁၈ ခု (unit ၈၊ integration ၁၀) ရှိသည်။ X11 display မရှိလျှင် GPU test များက skip (exit 77) ဖြစ်သည်။

## $\color{red}{\text{Run}}$

```bash
# GUI - Gazebo VR run (WiVRn dashboard ဖွင့်ထားရန်)
cd "$(git rev-parse --show-toplevel)"
unset PYTHONPATH PYTHONHOME
source ~/.bash_vr
pgrep -f wivrn-dashboard >/dev/null || { flatpak run --unset-env=LD_PRELOAD io.github.wivrn.wivrn >/dev/null 2>&1 & sleep 5; }
V=openxr_ws/VRRobotics
GZ_GUI_PLUGIN_PATH="$V/build" \
GZ_SIM_SYSTEM_PLUGIN_PATH="$V/build${GZ_SIM_SYSTEM_PLUGIN_PATH:+:$GZ_SIM_SYSTEM_PLUGIN_PATH}" \
gz sim --force-version 8 -v 4 \
  --gui-config "$V/simulators/gazebo_harmonic/config/gui.config" \
  "$V/simulators/gazebo_harmonic/worlds/vr_interaction.sdf"
```

```bash
# CLI - environment doctor (requirements/linux.yaml ကိုဖတ်ပြီး စစ်)
cd "$(git rev-parse --show-toplevel)"
unset PYTHONPATH PYTHONHOME
./openxr_ws/VRRobotics/tools/doctor.sh           # စစ်ရုံ
./openxr_ws/VRRobotics/tools/doctor.sh --build   # စစ် -> build -> ctest -> launch command
```

Panel ထဲက ခလုတ်များသည် Step 46 အတိုင်းဖြစ်ပြီး **Reload Bindings** နှင့် **Mode indicator** (subtitle ဘေး) ထပ်တိုးထားသည်။

## $\color{red}{\text{Debian Package}}$

[tools/build_deb.sh](./tools/build_deb.sh) သည် build → ctest → `cmake --install` → `dpkg-shlibdeps` → `dpkg-deb` ဖြင့် `dist/vrrobotics-gz-harmonic_<version>_amd64.deb` ကို ထုတ်သည်။ Ubuntu 22.04 + Gazebo Harmonic စက်တိုင်းတွင် source မလိုဘဲ install လုပ်နိုင်သည်။

```bash
cd "$(git rev-parse --show-toplevel)"
unset PYTHONPATH PYTHONHOME
./openxr_ws/VRRobotics/tools/build_deb.sh                 # build + ctest + package
./openxr_ws/VRRobotics/tools/build_deb.sh --skip-tests    # ctest မပါ
./openxr_ws/VRRobotics/tools/build_deb.sh --version 0.2.0 --output /tmp/debs
```

```bash
# GUI - target စက်ပေါ်တွင် (OSRF Gazebo apt repository ထည့်ထားရန်)
sudo apt install ./vrrobotics-gz-harmonic_*_amd64.deb
vrrobotics-doctor                  # runtime / driver / plugin library စစ်
vrrobotics-sim                     # vr_interaction.sdf ဖြင့် စ
vrrobotics-sim my_world.sdf -r     # world အခြား + gz sim argument
```

| Package ထဲ | နေရာ |
|---|---|
| `libGazeboOpenXR.so`၊ `libVRGrab.so` | `/opt/vrrobotics/lib` |
| `libopenxr_loader.so.1` (repo SDK မှ၊ Ubuntu 22.04 ၏ loader ထက်သစ်) | `/opt/vrrobotics/lib` (plugin က RUNPATH `$ORIGIN` ဖြင့်ရှာ) |
| YAML profiles | `/opt/vrrobotics/profiles` (plugin default၊ `GZ_OPENXR_PROFILE` ဖြင့်ပြောင်းနိုင်) |
| `gui.config`၊ worlds | `/opt/vrrobotics/config`၊ `/opt/vrrobotics/worlds` |
| `vrrobotics-sim`၊ `vrrobotics-doctor` | `/usr/bin` (symlink) |

- `Depends` ကို `dpkg-shlibdeps` က linked library များမှ တွက်ပြီး Gazebo က နာမည်ဖြင့် load လုပ်သော package များ (`gz-sim8-cli`၊ `libgz-sim8-plugins`၊ `libgz-physics7-dartsim`၊ `libgz-rendering8-ogre2`၊ QML module) ကို script ထဲတွင် ထည့်ထားသည်။
- WiVRn runtime (flatpak) နှင့် `~/.config/openxr/1/active_runtime.json` ကို package မပါပါ။ [install_ubutnu22_depen.sh](../bash/install_ubutnu22_depen.sh) သို့မဟုတ် [00_openxr_setup.md](../../readme/gz-harmonic/00_openxr_setup.md) အတိုင်း ထည့်ပါ။
- Source tree မှ `doctor.sh` သည် build dependency များကို စစ်ပြီး install လုပ်ထားသော `vrrobotics-doctor` သည် `gz sim` နှင့် plugin library resolve ဖြစ်မဖြစ်ကိုသာ စစ်သည်။

## $\color{red}{\text{Configuration}}$

Settings ဖတ်သည့်အစဉ်: **code default → [profiles/app.yaml](./profiles/app.yaml) → `GZ_OPENXR_*` environment**။ `GZ_OPENXR_*` ကို [config/Settings.cc](./config/Settings.cc) တစ်နေရာတည်းမှာသာ ဖတ်ပြီး plugin စချိန်တွင် `[Settings]` log အဖြစ် တစ်ကြိမ်ထုတ်သည်။

| Environment variable | Profile key | မူလတန်ဖိုး |
|---|---|---|
| `GZ_OPENXR_PROFILE` | — (app.yaml path) | `profiles/app.yaml` |
| `GZ_OPENXR_BINDINGS` | `xr.bindings` | `bindings/default.yaml` |
| `GZ_OPENXR_CONTROLS` | — (Step 46 `controls.conf`၊ legacy) | မရှိ |
| `GZ_OPENXR_RENDER_SCALE` | `graphics.render_scale` | 1.0 |
| `GZ_OPENXR_FOV_OVERSCAN` | `graphics.fov_overscan` | 0.15 |
| `GZ_OPENXR_MSAA` | `graphics.msaa` | 4 |
| `GZ_OPENXR_REFRESH_HZ` | `graphics.refresh_hz` | 90 |
| `GZ_OPENXR_VSYNC` | `graphics.vsync` | false |
| `GZ_OPENXR_RAY_DISTANCE` | `interaction.ray_distance` | 10 m |
| `GZ_OPENXR_DASHBOARD_MODE` | `visualization.dashboard_mode` | wrist |
| `GZ_OPENXR_DASHBOARD_SOURCE` | `visualization.dashboard_source` | sample |
| `GZ_OPENXR_DASHBOARD_MODEL` | `visualization.dashboard_model` | robot |
| `GZ_OPENXR_SELECT_DEBUG` | `logging.level: debug` | off |
| `GZ_OPENXR_DUMP_DIR` | — | မရှိ |

### $\color{cyan}{\text{ခလုတ် mapping ပြောင်းနည်း}}$

- Controller mapping သည် ၂ ဆင့်ဖြစ်သည်: [devices/meta_quest_touch.yaml](./profiles/devices/meta_quest_touch.yaml) (OpenXR path → logical input) နှင့် [bindings/default.yaml](./profiles/bindings/default.yaml) (logical input → action၊ mode အလိုက်)။
- Bindings ပြင်ပြီး panel ထဲက **Reload Bindings** နှိပ်ပါ။ VR session ပြန်စရန်မလိုပါ။ Device profile ပြောင်းမှသာ session ပြန်စရသည်။
- Mode အသစ်ထည့်ရန် `modes:` အောက်မှာ section ထည့်ပြီး `global:` မှာ `stick_click_right: cycle_mode` ကဲ့သို့ ချိတ်ပါ။ လက်ရှိ mode ကို panel နှင့် VR dashboard မှာ `MODE NAVIGATE` ပုံစံပြသည်။
- Step 46 `controls.conf` ကို `GZ_OPENXR_CONTROLS` ဖြင့် ဆက်သုံးနိုင်သည် (bindings သို့ အလိုအလျောက် ပြောင်းဖတ်၊ warning ထုတ်)။

### $\color{cyan}{\text{Requirements}}$

[profiles/requirements/linux.yaml](./profiles/requirements/linux.yaml) ကို plugin ([config/RequirementChecker.cc](./config/RequirementChecker.cc)) နှင့် [tools/doctor.sh](./tools/doctor.sh) နှစ်ခုလုံး ဖတ်သည်။ `enforce: error` ထားလျှင် requirement မပြည့်ပါက **Start VR Session** ကို ငြင်းသည်။ တန်ဖိုးများသည် နမူနာသာဖြစ်ပြီး project owner က သတ်မှတ်ရမည်။

References:
- [REFACTOR.md](../gz-harmonic/gazebo_openxr_step46_VR_Interaction/REFACTOR.md)
- [readme/gz-harmonic/47_VRRobotics_Refactor.md](../../readme/gz-harmonic/47_VRRobotics_Refactor.md)
- [CMakeLists.txt](./CMakeLists.txt)
