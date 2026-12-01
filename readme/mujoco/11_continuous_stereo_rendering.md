# $\color{#00c853}{\text{Continuous Stereo Rendering}}$

Project: [openxr_ws/mujoco/mujoco_openxr_step11_continuous_stereo_rendering](../../openxr_ws/mujoco/mujoco_openxr_step11_continuous_stereo_rendering)။

## $\color{red}{\text{Step 10 ထက် ထပ်တိုးထားသည်များ}}$

```mermaid
flowchart TD
    subgraph S10["Step 10 — ရှိပြီးသား"]
        Camera["XRCamera"]
        Initial["One shot stereo render နှင့် validation"]
        Runtime["XRRuntime"]
        Copy["Eye images acquire wait copy release"]
        Projection["Stereo projection layer submit"]
        Camera --> Initial --> Copy
        Runtime --> Copy --> Projection
    end
    subgraph S11["Step 11 — ထပ်တိုး continuous update"]
        Loop["Main render loop (frame တိုင်း)"]
        Limit{"နောက်ဆုံး render မှ 100 ms ပြည့်"}
        Update["UpdateStereoFrame — eye နှစ်ဖက် ပြန် render"]
        Reuse["ယခင် texture object ကိုပင် ဆက်သုံး"]
        Test["Y/U key — VR session မလိုသော start/stop"]
        Loop --> Limit
        Limit -- "ပြည့်" --> Update
        Limit -- "မပြည့်" --> Reuse
        Test --> Loop
    end
    Initial --> Loop
    Update --> Copy
    Reuse --> Copy

    classDef classNode fill:#90caf9,stroke:#1565c0,color:#102a43
    classDef methodNode fill:#a5d6a7,stroke:#2e7d32,color:#102a19
    classDef newMethod fill:#a5d6a7,stroke:#ef6c00,stroke-width:3px,color:#102a19
    classDef newStructure fill:#e0e0e0,stroke:#ef6c00,stroke-width:3px,color:#212121
    class Camera,Runtime classNode
    class Initial,Copy,Projection methodNode
    class Update newMethod
    class Loop,Limit,Reuse,Test newStructure
```

လိမ္မော်ရောင် ဘောင်များသည် [Step 10](./10_stereo_projection_layer_submission.md) ထက် ထပ်တိုးထားသော အပိုင်းများဖြစ်သည်။ ပထမ stereo render/validation ပြီးနောက် main render loop တွင် eye နှစ်ဖက်ကို `XRCamera::UpdateStereoFrame()` ဖြင့် ထပ် render လုပ်သည်။ Render ပြီးဆုံးချိန်မှ အနည်းဆုံး **100 ms** စောင့်ပြီးမှ နောက်တစ်ကြိမ် render လုပ်သောကြောင့် **10 FPS အများဆုံး diagnostic** ဖြစ်သည် (gz-harmonic reference အတိုင်း)။ GUI event rate နှင့် rendering load ကြောင့် အမှန်တကယ်ရရှိမည့်နှုန်းသည် ပိုနည်းနိုင်သည်။

`Y` (Start Continuous Test) / `U` (Stop Continuous Test) key များသည် OpenXR session state နှင့် **သီးခြား** independent flag (`continuousTestActive_`) ဖြစ်သည် — VR session စမ်းမထားဘဲ ဤ continuous update ကို စမ်းနိုင်သည်။ Session running ဖြစ်နေစဉ် `Stop Continuous Test` ကိုနှိပ်လျှင် texture refresh ရပ်သော်လည်း Step 9/10 ၏ swapchain copy/projection submission သည် နောက်ဆုံးရရှိထားသော texture ဖြင့် ဆက်လုပ်မည်။ `Stop VR Session` သာလျှင် session နှင့် continuous test နှစ်ခုလုံးကို ရပ်သည်။

MuJoCo ၏ `EnsureTextures()` သည် GL texture object (name) ကို တစ်ကြိမ်သာ ဖန်တီးပြီး `glTexSubImage2D` ဖြင့်သာ ပြန်ရေးသောကြောင့် texture ID များ frame တိုင်း **မပြောင်းပါ** — ထို့ကြောင့် `UpdateStereoFrame()` သည် texture ID ပြောင်းမှန်း ပြန်စစ်ရန် မလိုတော့ဘဲ `RenderStereo()` ကိုသာ ပြန်ခေါ်သည် (Ogre2 ကဲ့သို့ frame တိုင်း texture ID အသစ်ပြန်ထုတ်ပေးနိုင်သော engine နှင့် ကွာခြားချက်)။ Update မအောင်မြင်လျှင် error ပြပြီး continuous test ကို အလိုအလျောက် ရပ်သည်။

### $\color{cyan}{\text{Head tracking နှင့် Quest Auto Calibration (ထပ်တိုး)}}$

`openxr_ws/gz-harmonic/gazebo_openxr_step11_continuous_stereo_rendering` directory ၏ လက်ရှိ source code တွင် documented step11 scope ထက် ကျော်လွန်သော `XRPoseConverter`/`QuestCalibration`/`UpdateTrackedViews` (head tracking + Quest calibration wizard, `history.md` ၏ "Step 34–38" နှင့် သက်ဆိုင်) ပါရှိသည်ကို တွေ့ရသည်။ ဤ MuJoCo port တွင် ထို feature ကို အောက်ပါအတိုင်း ပြန်လည် implement လုပ်ထားသည်။

```mermaid
flowchart TD
    Locate["XRRuntime::LocateStereoViews (xrLocateViews)"]
    CalibObs["CalibrationPoseObserver — QuestCalibration::AddOpenXRPose"]
    TrackObs["TrackedViewsObserver — XRCamera::UpdateTrackedViews"]
    Convert["XRPoseConverter — OpenXR → FLU quaternion remap"]
    Mocap["mocap_pos/mocap_quat — xr_tracked_left/right_anchor"]
    Kinematics["mj_kinematics — cam_xpos/cam_xmat ချက်ချင်းပြန်တွက်"]
    Fixed["mjCAMERA_FIXED — xr_tracked_left/right_eye"]
    Wizard["QuestCalibration — 24 state wizard (A/SPACE/BACKSPACE)"]

    Locate --> CalibObs --> Wizard
    Locate --> TrackObs --> Convert --> Mocap --> Kinematics --> Fixed

    classDef classNode fill:#90caf9,stroke:#1565c0,color:#102a43
    classDef newMethod fill:#a5d6a7,stroke:#ef6c00,stroke-width:3px,color:#102a19
    classDef newStructure fill:#e0e0e0,stroke:#ef6c00,stroke-width:3px,color:#212121
    class Locate classNode
    class CalibObs,TrackObs,Convert,Kinematics newMethod
    class Mocap,Fixed,Wizard newStructure
```

- **mocap body ဖြင့် dynamic camera pose** — Manual `mjvGLCamera` field override (position/forward/up ကို တိုက်ရိုက်ရေးခြင်း) ကို စမ်းရာ camera center ကွာသွားသော bug တွေ့ခဲ့သောကြောင့် (steps 05 မှာ ရှင်းထားသည့် ပြဿနာအတိုင်း)၊ dynamic eye pose အတွက်လည်း manual hack ကို ထပ်မသုံးပါ။ [models/shapes.xml](../../openxr_ws/mujoco/mujoco_openxr_step11_continuous_stereo_rendering/models/shapes.xml) ထဲ `xr_tracked_left_anchor`/`xr_tracked_right_anchor` (`mocap="true"` body) နှစ်ခု ထည့်ပြီး eye တစ်ခုစီ ၎င်း၏ child camera (`xr_tracked_left_eye`/`xr_tracked_right_eye`) ကို `mjCAMERA_FIXED` ဖြင့်ပင် render သည်။ Frame တိုင်း `data->mocap_pos`/`data->mocap_quat` ကို eye pose အသစ်ဖြင့် ရေးပြီး `mj_kinematics()` ကို ထပ်ခေါ်ကာ `cam_xpos`/`cam_xmat` ကို delay မရှိ refresh လုပ်သည် — ဒီနည်းလမ်းကို GLFW sanity test အနည်းငယ်ဖြင့် သီးခြား အတည်ပြုပြီးမှ ရွေးချယ်ခဲ့သည်။
- **XRPoseConverter** ([XRPoseConverter.hh](../../openxr_ws/mujoco/mujoco_openxr_step11_continuous_stereo_rendering/include/XRPoseConverter.hh)) — gz-harmonic ၏ OpenXR→FLU (Forward-Left-Up) remap formula ကို **မပြောင်းလဲဘဲ** ကူးယူထားသည်။ gz-math dependency မလိုစေရန် [XRMath.hh](../../openxr_ws/mujoco/mujoco_openxr_step11_continuous_stereo_rendering/include/XRMath.hh) ဟု ခေါ်သော lightweight Vector3/Quaternion/Pose3 helper အသစ် ရေးထားသည်။ `xr_tracked_*_eye` camera ၏ MJCF `xyaxes="0 -1 0 0 0 1"` သည် body-local frame ကို FLU convention (forward=+X, left=+Y, up=+Z) အတိုင်း တိုက်ရိုက် ကိုက်ညီအောင် သတ်မှတ်ထားသောကြောင့် FLU→MuJoCo-world remap ထပ်မလိုအပ်ပါ။
- **worldAnchor_** (`XRCamera.cc`) — calibration-free neutral head pose ကို MuJoCo world ထဲ `pos=(0,-3,1.6)`၊ Z-axis ပတ် +90° rotation ဖြင့် သတ်မှတ်ထားသည် (shapes.xml ၏ static `xr_left_eye`/`xr_right_eye` layout နှင့် ထပ်တူကျစေရန်)။ Head pose ၏ world pose = `worldAnchor_ * neutralPose.Inverse() * currentPose` ဖြစ်ပြီး `R` (Recenter VR) ကိုနှိပ်တိုင်း `neutralPose` ကို လက်ရှိ head orientation ဖြင့် ပြန်သတ်မှတ်သည်။
- **QuestCalibration** ([QuestCalibration.hh](../../openxr_ws/mujoco/mujoco_openxr_step11_continuous_stereo_rendering/include/QuestCalibration.hh)/[.cc](../../openxr_ws/mujoco/mujoco_openxr_step11_continuous_stereo_rendering/src/QuestCalibration.cc)) — gz-harmonic ၏ 24-state wizard (rotation 12 + position 12) ကို algorithm/timing/validation/JSON schema **အားလုံး မပြောင်းလဲဘဲ** gz-math မပါသော port ဖြစ်သည်။ `A` (Start Auto Calibration) → `SPACE` (Ready — pose ရောက်ပြီဟု အတည်ပြု) → hold 5-10 စက္ကန့် → `BACKSPACE` (Cancel) ဖြင့် ထိန်းချုပ်သည်။ Panel အစိမ်း/အနီ color indicator မရှိသောကြောင့် status overlay (`mjr_overlay`) ထဲ instruction/count-up/state ကို text အဖြစ် ပြသည်။ အောင်မြင်သော calibration ကို `$XDG_CONFIG_HOME/mujoco_openxr/quest_calibration.json` (gz-harmonic ၏ `gazebo_openxr` လမ်းကြောင်းကို `mujoco_openxr` ဟု ပြောင်းထားသည်) တွင် သိမ်းသည်။ မအောင်မြင်သော/ဆက်လက်မပြီးစီးသော attempt ကို `quest_calibration_last_attempt.json` တွင် သိမ်းသည်။
- **Synthetic pose ဖြင့် end-to-end validation** — Session ဤ feature ကို ရေးစဉ် real Quest headset မရှိခဲ့သောကြောင့် `XrPosef` sample များကို [XRPoseConverter::Orientation](../../openxr_ws/mujoco/mujoco_openxr_step11_continuous_stereo_rendering/include/XRPoseConverter.hh) ၏ inverse ဖြင့် တွက်ချက်ပြီး 12-state rotation wizard ကို အစအဆုံး run ကြည့်ခဲ့သည် — မှန်ကန်သော direction အားလုံးဖြင့် `SUCCESS` ရရှိပြီး၊ တမင် direction မှားထည့်ကြည့်သောအခါ `FAILED` ကိုလည်း မှန်ကန်စွာ ထုတ်ပြခဲ့သည် (JSON report ၂ မျိုးစလုံး အတည်ပြုပြီးဖြစ်သည်)။ [tests/QuestCalibrationTest.cc](../../openxr_ws/mujoco/mujoco_openxr_step11_continuous_stereo_rendering/tests/QuestCalibrationTest.cc) က state ၂ ခု (neutral + yaw −90°) ကို အတို run လုပ်ပြီး hold-accept/state-advance pipeline ကို `ctest` မှ ပုံမှန် စစ်ပေးသည် (gz-harmonic reference တွင် ဤ test မရှိပါ)။

**ကန့်သတ်ချက်များ:** Per-eye FOV ကို runtime ၏ `XrFovf` အတိုင်း dynamic မလိုက်ပါသေးပါ (MJCF ၏ ပုံသေ `fovy="90"` ကိုသာ သုံးသည် — static eye camera များနှင့် အတူတူ ကန့်သတ်ချက်)။ Per-eye IPD ကိုမူ eye တစ်ခုစီ ကိုယ်ပိုင် mocap anchor ဖြင့် runtime ၏ အမှန်တကယ် left/right view position ကို တိုက်ရိုက်အသုံးပြုထားသောကြောင့် static eye camera များထက် ပိုမှန်ကန်သည်။

## $\color{red}{\text{Q1. VR headset မပါဘဲ run လို့ရသလား}}$

ရပါသည်။ `Y` ဖြင့် stereo camera update ကို headset မပါဘဲ စမ်းပြီး `U` ဖြင့် ရပ်နိုင်သည်။ `T` သည် ယခင် one-shot diagnostic အဖြစ် ဆက်ရှိသည်။ Head tracking/calibration (`A`/`SPACE`/`BACKSPACE`/`R`) အတွက်မူ **VR session (runtime + headset) လိုအပ်သည်** — `calibirateQuest()` သည် `IsSessionRunning()` false ဖြစ်လျှင် "Please start VR Session before calibration" ဟု ငြင်းဆန်သည်။ QuestCalibration ၏ core logic ကို synthetic pose ဖြင့် headset မပါဘဲ `tests/QuestCalibrationTest.cc` မှ စမ်းနိုင်သည်။

## $\color{red}{\text{Q2. Build နှင့် run ဘယ်လိုလုပ်မလဲ}}$

```bash
# CLI
cd openxr_ws/mujoco/mujoco_openxr_step11_continuous_stereo_rendering
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j8
ctest --test-dir build --output-on-failure
```

```bash
# GUI
./build/MujocoOpenXR models/shapes.xml
```

Headset မပါဘဲ စမ်းရန် `Y` ကိုနှိပ်ပါ။ Status overlay တွင် `Continuous stereo test running` ပေါ်ပြီး terminal တွင် continuous stereo frame ၆၀ တိုင်း (~6 စက္ကန့်) log ထွက်မည် (`[XRCamera] Continuous Stereo Frame: 60 | Left: ... | Right: ...`)။ `U` သည် headset မပါသော test ကိုသာ ရပ်သည်။ VR session running ဖြစ်နေပါက VR rendering ဆက်လုပ်မည်။ `X` (Stop VR Session) သည် session နှင့် test ကို ရပ်ရန် သုံးပါ။

Headset ချိတ်ပြီး `C`၊ `S` ဖြင့် session စတင်ပါ။ `A` ကိုနှိပ်ပြီး instruction ကို status overlay မှာ ဖတ်ပါ။ Quest ကို ညွှန်းထားသော direction သို့ ရွှေ့/လှည့်ပြီး `SPACE` နှိပ်လျှင် 5-10 စက္ကန့် count-up စတင်မည်။ Hold မတည်ငြိမ်လျှင် state ကို ထပ်ကြိုးစားရန် instruction ပြန်ပေါ်မည်။ ၂၄ state ပြီးဆုံးလျှင် PASS/FAIL ကို status overlay နှင့် `$XDG_CONFIG_HOME/mujoco_openxr/quest_calibration.json` တွင် ကြည့်ပါ။ `BACKSPACE` ဖြင့် မည်သည့်အချိန်မဆို ရပ်နိုင်သည်။ `R` ဖြင့် VR session running ချိန် tracking origin ကို လက်ရှိ head pose သို့ recenter လုပ်နိုင်သည်။

## $\color{red}{\text{Q3. ဘာကြောင့် 10 FPS ပဲရတာလဲ}}$

[MujocoOpenXR.cc](../../openxr_ws/mujoco/mujoco_openxr_step11_continuous_stereo_rendering/src/MujocoOpenXR.cc) ၏ `ServiceStereo()` တွင် `XRCamera::MillisecondsSinceLastStereoRender() >= 100` ဖြစ်မှသာ `UpdateStereoFrame()` ကို ခေါ်ထားသောကြောင့် ဖြစ်သည်။ `1000 ms ÷ 100 ms = 10 FPS` သည် **အများဆုံးနှုန်း** ဖြစ်ပြီး rendering နှင့် GUI event စောင့်ချိန်ကြောင့် လက်တွေ့တွင် ပိုနည်းနိုင်သည်။ ဤ limit သည် gz-harmonic reference ၏ continuous OGRE2 rendering တည်ငြိမ်မှုကို အရင်စမ်းရန် သတ်မှတ်ထားသော diagnostic limit ဖြစ်ပြီး hardware ၏ အမြင့်ဆုံး FPS ကို ဆိုလိုခြင်းမဟုတ်ပါ။ **Head tracking (`UpdateTrackedViews`) သည် ဤ 100 ms rate limit နှင့် မသက်ဆိုင်ပါ** — VR session running ချိန်တွင် `XRRuntime::RenderFrame()` ၏ `xrLocateViews` အောင်မြင်တိုင်း frame တိုင်း ခေါ်သည် (OpenXR frame rate အတိုင်း)။ Eye FOV မကိုက်ညီမှု (Q&A အပေါ်ပိုင်း ကန့်သတ်ချက်) ကြောင့် headset ဖြင့် စမ်းရာတွင် [Step 10](./10_stereo_projection_layer_submission.md) ၏ သတိပေးချက်ကို ဆက်လက် လိုက်နာပါ။

