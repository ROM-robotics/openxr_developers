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

### $\color{cyan}{\text{Scope ကန့်သတ်ချက် — head tracking မပါ}}$

`openxr_ws/gz-harmonic/gazebo_openxr_step11_continuous_stereo_rendering` directory ၏ လက်ရှိ source code (`XRPoseConverter`၊ `QuestCalibration`၊ `UpdateTrackedViews`) သည် [11_ContinuousStereoRendering.md](./11_ContinuousStereoRendering.md) တွင် မှတ်တမ်းတင်ထားသော **documented step11 scope** ထက် ကျော်လွန်ပြီး နောက်ပိုင်း session များ (head tracking/recenter/calibration) အတွက် ဆက်လက်တိုးချဲ့ထားသော code ဖြစ်သည်ဟု တွေ့ရသည် (`history.md` ရှိ "Step 34–38" ကိုလည်း ကြည့်ပါ)။ ဤ MuJoCo port သည် **documented step11** (rate-limited continuous rendering + VR-independent start/stop test) ကိုသာ မှီငြမ်းထားပြီး head-tracking/calibration extension ကို ဤအဆင့်တွင် မထည့်သွင်းထားပါ။

## $\color{red}{\text{Q1. VR headset မပါဘဲ run လို့ရသလား}}$

ရပါသည်။ `Y` ဖြင့် stereo camera update ကို headset မပါဘဲ စမ်းပြီး `U` ဖြင့် ရပ်နိုင်သည်။ `T` သည် ယခင် one-shot diagnostic အဖြစ် ဆက်ရှိသည်။ တကယ့် OpenXR copy/projection အတွက် runtime၊ headset နှင့် X11/GLX context လိုသည်။

## $\color{red}{\text{Q2. Build နှင့် run ဘယ်လိုလုပ်မလဲ}}$

```bash
# CLI
cd openxr_ws/mujoco/mujoco_openxr_step11_continuous_stereo_rendering
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j8
```

```bash
# GUI
./build/MujocoOpenXR models/shapes.xml
```

Headset မပါဘဲ စမ်းရန် `Y` ကိုနှိပ်ပါ။ Status overlay တွင် `Continuous stereo test running` ပေါ်ပြီး terminal တွင် continuous stereo frame ၆၀ တိုင်း (~6 စက္ကန့်) log ထွက်မည် (`[XRCamera] Continuous Stereo Frame: 60 | Left: ... | Right: ...`)။ `U` သည် headset မပါသော test ကိုသာ ရပ်သည်။ VR session running ဖြစ်နေပါက VR rendering ဆက်လုပ်မည်။ `X` (Stop VR Session) သည် session နှင့် test ကို ရပ်ရန် သုံးပါ။

## $\color{red}{\text{Q3. ဘာကြောင့် 10 FPS ပဲရတာလဲ}}$

[MujocoOpenXR.cc](../../openxr_ws/mujoco/mujoco_openxr_step11_continuous_stereo_rendering/src/MujocoOpenXR.cc) ၏ `ServiceStereo()` တွင် `XRCamera::MillisecondsSinceLastStereoRender() >= 100` ဖြစ်မှသာ `UpdateStereoFrame()` ကို ခေါ်ထားသောကြောင့် ဖြစ်သည်။ `1000 ms ÷ 100 ms = 10 FPS` သည် **အများဆုံးနှုန်း** ဖြစ်ပြီး rendering နှင့် GUI event စောင့်ချိန်ကြောင့် လက်တွေ့တွင် ပိုနည်းနိုင်သည်။ ဤ limit သည် gz-harmonic reference ၏ continuous OGRE2 rendering တည်ငြိမ်မှုကို အရင်စမ်းရန် သတ်မှတ်ထားသော diagnostic limit ဖြစ်ပြီး hardware ၏ အမြင့်ဆုံး FPS ကို ဆိုလိုခြင်းမဟုတ်ပါ။ Head tracking နှင့် FOV မကိုက်ညီသေးသောကြောင့် headset ဖြင့် စမ်းရာတွင် [Step 10](./10_stereo_projection_layer_submission.md) ၏ သတိပေးချက်ကို လိုက်နာပါ။
