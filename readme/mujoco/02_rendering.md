# $\color{#00c853}{\text{MuJoCo Scene Discovery နှင့် OpenXR View Inspection}}$

Project: [openxr_ws/mujoco/mujoco_openxr_step02_rendering](../../openxr_ws/mujoco/mujoco_openxr_step02_rendering)။ [gz-harmonic step02](./02_render.md) ၏ `XRCamera` class ကို MuJoCo အတွက် ပြန်ရေးထားသည်။

## $\color{red}{\text{Step 1 ထက် ထပ်တိုးထားသည်များ}}$

```mermaid
flowchart TD
    subgraph S1["Step 1 — ရှိပြီးသား"]
        OnRender["MujocoOpenXR::OnRender"] --> Runtime["XRRuntime class"]
        Runtime --> Frame["RenderFrame — diagnostic frame"]
    end
    subgraph S2["Step 2 — ထပ်တိုး"]
        Camera["XRCamera class"]
        FindScene["FindScene — xr_left_eye/xr_right_eye lookup"]
        Create["CreateStereoCameras"]
        Inspect["InspectViewConfiguration"]
        Camera --> FindScene --> Create
        Runtime --> Inspect
    end
    OnRender --> Camera

    classDef classNode fill:#90caf9,stroke:#1565c0,color:#102a43
    classDef methodNode fill:#a5d6a7,stroke:#2e7d32,color:#102a19
    classDef newMethod fill:#a5d6a7,stroke:#ef6c00,stroke-width:3px,color:#102a19
    classDef structureNode fill:#e0e0e0,stroke:#616161,color:#212121
    class Runtime,Camera classNode
    class Frame methodNode
    class FindScene,Create,Inspect newMethod
    class OnRender structureNode
```

လိမ္မော်ရောင် ဘောင်များသည် [Step 1](./01_start_mujoco_openxr_project.md) ထက် ထပ်တိုးထားသော အပိုင်းများဖြစ်သည်။

- Gazebo step02 သည် runtime engine ထဲက scene ကို asynchronous ရှာရသော်လည်း MuJoCo app တွင် model ကို `main.cc` က synchronous load လုပ်ထားပြီးသားဖြစ်သောကြောင့် `XRCamera::FindScene()` သည် loaded `mjModel*` ရှိ `xr_left_eye`/`xr_right_eye` named `<camera>` element နှစ်ခု ရှိမရှိကိုသာ `mj_name2id()` ဖြင့် စစ်သည်။ မရှိသေးလျှင် terminal တွင် "Waiting for xr_left_eye/xr_right_eye camera definitions" ဟု တစ်ကြိမ်သာ ပြသည်။
- `CreateStereoCameras()` သည် ဤအဆင့်တွင် GL texture/FBO တစ်ခုမှ မဖန်တီးသေးပါ — camera ID နှစ်ခု valid ဖြစ်ကြောင်းသာ မှတ်တမ်းတင်သည်။ MJCF ထဲက camera pose ကို [models/shapes.xml](../../openxr_ws/mujoco/mujoco_openxr_step02_rendering/models/shapes.xml) တွင် `xyaxes` attribute ဖြင့် တိုက်ရိုက်သတ်မှတ်ထားသည် (diagnostic IPD 0.064 m၊ resolution 1024x1024)။ Ogre2 ကဲ့သို့ runtime-created camera object မဟုတ်ဘဲ model file ထဲ pre-authored camera ကို အားကိုးခြင်းသည် MuJoCo ၏ public/documented `mjCAMERA_FIXED` path ကို အသုံးပြုရန်ဖြစ်သည် ([step05](./05_texture_rendering.md) တွင် အသေးစိတ် ရှင်းပြမည်)။
- `XRRuntime::InspectViewConfiguration()` သည် gz-harmonic version နှင့် တူညီသည် — `xrEnumerateViewConfigurationViews` ဖြင့် eye တစ်ဖက်စီ၏ recommended resolution/sample count ကို ရှာပြီး `xrEnumerateSwapchainFormats` ဖြင့် supported OpenGL format များကို terminal တွင် ပြသည်။ Session running ဖြစ်မှသာ ခေါ်သည်။
- Frame loop သည် composition layer မပါသေးသော diagnostic frame များသာ ပို့သေးသည်။ Swapchain ဖန်တီးခြင်း၊ texture rendering၊ head tracking တို့ **မပါသေးပါ**။

## $\color{red}{\text{Q1. VR headset မပါဘဲ run လို့ရသလား}}$

ရပါသည်။ Window ကို ဖွင့်နိုင်သည်။ သို့သော် session running ဖြစ်မှသာ `FindScene`/`CreateStereoCameras`/`InspectViewConfiguration` ကို ခေါ်သောကြောင့် OpenXR runtime၊ headset နှင့် GLX context လိုသည်။

## $\color{red}{\text{Q2. Build နှင့် run ဘယ်လိုလုပ်မလဲ}}$

```bash
# CLI
cd openxr_ws/mujoco/mujoco_openxr_step02_rendering
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j8
```

```bash
# GUI
./build/MujocoOpenXR models/shapes.xml
```

Runtime/headset ချိတ်ပြီး `C`၊ ထို့နောက် `S` ကိုနှိပ်ပါ။ Session running ဖြစ်ပြီးချိန် terminal တွင် `[XRCamera] MuJoCo Scene Ready`၊ `Stereo Cameras Created`၊ `[XRRuntime] View count`နှင့် supported format များကို ကြည့်နိုင်သည်။
