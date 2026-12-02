# $\color{#00c853}{\text{Step 44 VR Dashboard}}$

Project: [openxr_ws/gz-harmonic/gazebo_openxr_step44_VR_Dashboard](../../openxr_ws/gz-harmonic/gazebo_openxr_step44_VR_Dashboard)။
Step 43 ([43_ThumbstickHaptics.md](./43_ThumbstickHaptics.md)) ကို ကူးယူပြီး ဆက်လုပ်ထားသည်။ Step 43 မူရင်းကို မပြင်ပါ။

## $\color{red}{\text{ရည်ရွယ်ချက်}}$

VR ထဲတွင် robot ၏ အခြေအနေနှင့် စနစ်ကျန်းမာရေးကို dashboard တစ်ခုအဖြစ်ပြသည်။ World ထဲတွင် robot မရှိသေးသောကြောင့် robot data အားလုံးသည် **sample (တီထွင်ထားသော) တန်ဖိုး** ဖြစ်ပြီး dashboard ပေါ်တွင် `SAMPLE DATA` ဟုအမြဲပြသည်။ Robot ရှိလာသောအခါ source class တစ်ခုကို ဖြည့်ရုံဖြင့် ပြောင်းနိုင်သည်။

## $\color{red}{\text{ပြသသော data}}$

| အမျိုးအစား | Data | လက်ရှိ ရင်းမြစ် |
|---|---|---|
| Robot | Position X Y Z၊ Linear နှင့် Angular velocity၊ Joint angles (6)၊ Motor temperature (4)၊ Battery (percent၊ voltage၊ current၊ charging)၊ Collision (အမည်များပါ) | Sample (invented) |
| System | CPU % | `/proc/stat` (အစစ်) |
| System | GPU % နှင့် VRAM | NVML (`libnvidia-ml.so.1` ကို run time တွင် ဖွင့်၊ မရှိလျှင် `n/a`) (အစစ်) |
| System | FPS နှင့် Frame time / budget | `XRRuntime` ၏ frame stats (အစစ်) |
| System | Network latency | Sample (invented)။ WiVRn သည် OpenXR app သို့ မပေးသောကြောင့် |

## $\color{red}{\text{ဖွဲ့စည်းပုံ}}$

```mermaid
classDiagram
    class RobotTelemetrySource {
        +Name()
        +Read(t)
    }
    class SampleRobotTelemetrySource
    class GazeboRobotTelemetrySource
    class SystemMonitor
    class NetworkLatencyProbe
    class DashboardRenderer {
        +Render(data)
    }
    class XRDashboard {
        +Start()
        +TakeImage()
    }
    class XRQuadLayer {
        +Upload(rgba)
        +Layer(space, pose, size)
    }
    RobotTelemetrySource <|-- SampleRobotTelemetrySource
    RobotTelemetrySource <|-- GazeboRobotTelemetrySource
    NetworkLatencyProbe <|-- SampleNetworkLatencyProbe
    XRDashboard --> RobotTelemetrySource
    XRDashboard --> SystemMonitor
    XRDashboard --> NetworkLatencyProbe
    XRDashboard --> DashboardRenderer
    XRDashboard ..> XRQuadLayer : image
    classDef cls fill:#1e66f5,color:#ffffff
    classDef override fill:#e64553,color:#ffffff
    class RobotTelemetrySource,SystemMonitor,NetworkLatencyProbe,DashboardRenderer,XRDashboard,XRQuadLayer cls
    class SampleRobotTelemetrySource,GazeboRobotTelemetrySource,SampleNetworkLatencyProbe override
```

- [Telemetry.hh](../../openxr_ws/gz-harmonic/gazebo_openxr_step44_VR_Dashboard/include/Telemetry.hh) — Qt, Gazebo, OpenXR မလိုသော data struct များ (`RobotState`၊ `SystemState`၊ `DashboardData`)။
- [RobotTelemetrySource.hh](../../openxr_ws/gz-harmonic/gazebo_openxr_step44_VR_Dashboard/include/RobotTelemetrySource.hh) — robot source interface။ `SampleRobotTelemetrySource` (လည်ပတ်နေသော demo robot) နှင့် `GazeboRobotTelemetrySource` (အလွတ် skeleton၊ topic စာရင်းကို comment ထဲရေးထား) ပါသည်။
- [SystemTelemetry.hh](../../openxr_ws/gz-harmonic/gazebo_openxr_step44_VR_Dashboard/include/SystemTelemetry.hh) — `SystemMonitor` (CPU၊ GPU)၊ `NetworkLatencyProbe` interface နှင့် sample။
- [DashboardRenderer.hh](../../openxr_ws/gz-harmonic/gazebo_openxr_step44_VR_Dashboard/include/DashboardRenderer.hh) — `QPainter` ဖြင့် 1024 x 640 image ဆွဲသည်။ Panel ၇ ခု၊ အစိမ်း/ဝါ/အနီ အဆင့်ခွဲ၊ robot မရှိလျှင် `--`။
- [XRDashboard.hh](../../openxr_ws/gz-harmonic/gazebo_openxr_step44_VR_Dashboard/include/XRDashboard.hh) — worker thread တွင် တစ်စက္ကန့် ၄ ကြိမ်ဆွဲသဖြင့် VR frame budget (11 ms) ကို မစားပါ။ Dashboard ဝှက်ထားလျှင် ရပ်နေသည်။
- [XRQuadLayer.hh](../../openxr_ws/gz-harmonic/gazebo_openxr_step44_VR_Dashboard/include/XRQuadLayer.hh) — OpenXR quad layer swapchain။ Image အသစ်ရမှ upload လုပ်ပြီး ကြားထဲ layer ကို frame တိုင်း ထပ်တင်သည်။ OpenGL texture သည် အောက်ဆုံးအတန်းမှ စသောကြောင့် upload တွင် အတန်းများကို ပြောင်းပြန်လှန်သည်။
- [XRRuntime.cc](../../openxr_ws/gz-harmonic/gazebo_openxr_step44_VR_Dashboard/src/XRRuntime.cc) — projection layer အပေါ်တွင် quad layer ကို ထပ်တင်သည်။ Head-locked `VIEW` space ကိုလည်း ဖန်တီးသည်။

## $\color{red}{\text{ထိန်းချုပ်ပုံ}}$

ဘယ်လက် thumbstick ကို ဖိနှိပ်တိုင်း mode ပြောင်းသည်: **Wrist** (ဘယ်လက် controller အပေါ်တွင် 32 x 20 cm) → **HUD** (ခေါင်းနှင့်အတူလိုက်၊ ရှေ့ 0.8 m အောက်နည်းနည်း) → **Off**။ `gz` log: `[XRDashboard] mode ...`။

## $\color{red}{\text{Robot ရှိလာသောအခါ}}$

1. [RobotTelemetrySource.cc](../../openxr_ws/gz-harmonic/gazebo_openxr_step44_VR_Dashboard/src/RobotTelemetrySource.cc) ထဲက `GazeboRobotTelemetrySource::Read()` ရှိ TODO ကိုဖြည့်သည် (`gz-transport` topic subscribe၊ `origin = Live`)။
2. `GZ_OPENXR_DASHBOARD_SOURCE=gazebo GZ_OPENXR_DASHBOARD_MODEL=<model အမည်> gg` ဖြင့် ရွေးသည်။ `LIVE` tag ပေါ်လာမည်။
3. Network latency အတွက် `NetworkLatencyProbe` subclass အသစ်တစ်ခုရေးသည်။

```bash
# build
cd /home/mr_robot/Desktop/Git/openxr_developers/openxr_ws/gz-harmonic/gazebo_openxr_step44_VR_Dashboard
. "../../bash/. bash_vr_example"
bbvr
```

```bash
# GUI
gg
```

```bash
# CLI
gg 2>&1 | grep --line-buffered -E '^\[XRDashboard\]|^\[XRQuadLayer\]'
```

```bash
ctest --test-dir build --output-on-failure
```

## $\color{red}{\text{စမ်းသပ်မှု}}$

- `TelemetryTest` — sample robot ၏ field အားလုံးပါခြင်း၊ joint က range အတွင်းရှိခြင်း၊ velocity က စက်ဝိုင်းနှင့် ကိုက်ခြင်း၊ ၂၀ စက္ကန့်လျှင် ၃ စက္ကန့် collision၊ skeleton က "no robot" ပေးခြင်း၊ CPU % တွက်ပုံနှင့် `/proc/stat` အစစ်။
- `DashboardRendererTest` — image အရွယ်၊ အကွေးထောင့် alpha၊ collision panel တွင် CLEAR အစိမ်း၊ COLLISION အနီ၊ robot မရှိလျှင် အရောင်မပါခြင်း။ Test run သည် `build/dashboard_*.png` ကိုထုတ်သည်။
- `XRRuntimeSwapchainTest` — view space ထပ်ဖန်တီးသဖြင့် destruction order ကို ပြင်စစ်သည်။
- ctest 14 ခုလုံး pass။

## $\color{red}{\text{Live စမ်းသပ်မှု}}$

- User ပေးသော Quest screenshot တွင် dashboard သည် controller အနီးတွင် ပေါ်ကြောင်း၊ panel ၇ ခုပါကြောင်း၊ `SAMPLE DATA` tag နှင့် collision အနီရောင် ပါကြောင်း တွေ့ရသည်။
- ထိုပုံတွင် dashboard သည် **အပေါ်အောက်ပြောင်းပြန်** ဖြစ်နေသဖြင့် upload တွင် အတန်းလှန်ခြင်းကို ပြင်ထားသည်။ ပြင်ပြီးနောက် Quest ထဲတွင် မျက်စိဖြင့် ပြန်မစစ်ရသေးပါ။
- ပုံသည် အနည်းငယ်ဝါးနေသည်။ Layer ၏ pixel သိပ်သည်းဆ (1024 px ကို 0.32 m) နှင့် အလှုပ်ကြောင့်ဖြစ်နိုင်ပြီး ဆက်စစ်ရန်လို သည်။

## $\color{red}{\text{ကန့်သတ်ချက်}}$

- Robot data အားလုံးနှင့် network latency သည် sample။ CPU၊ GPU၊ FPS၊ frame time သာ အစစ်။
- Joint 6 ခု၊ motor 4 ခုအထိသာ ပြသည်။
- Wrist mode သည် ဘယ်လက် controller မ track ရလျှင် မပေါ်ပါ။
