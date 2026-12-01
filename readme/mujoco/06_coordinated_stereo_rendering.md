# $\color{#00c853}{\text{Coordinated Stereo Rendering}}$

Project: [openxr_ws/mujoco/mujoco_openxr_step06_coordinated_stereo_rendering](../../openxr_ws/mujoco/mujoco_openxr_step06_coordinated_stereo_rendering)။

## $\color{red}{\text{Step 5 ထက် ထပ်တိုးထားသည်များ}}$

```mermaid
flowchart TD
    subgraph S5["Step 5 — ရှိပြီးသား"]
        Runtime["XRRuntime class"] --> Cycle["OpenXR image acquire / wait / release"]
        Standalone["သီးခြား diagnostic scene (TextureRenderingDiagnostic)"]
    end
    subgraph S6["Step 6 — GUI app ထဲ render"]
        Loop["Main render loop (OnRender frame hook)"]
        App["MujocoOpenXR class"]
        Manual["T key (Test Stereo Rendering)<br/>သို့မဟုတ် running XR session"]
        Camera["XRCamera class"]
        Render["RenderStereo — eye နှစ်ခု offscreen render"]
        Validate["Texture ID နှစ်ခု ကွဲပြားမှန်း စစ်ဆေးမှု"]
        Loop --> App
        Manual --> App --> Camera
        Camera --> Render --> Validate
    end
    App --> Runtime

    classDef classNode fill:#90caf9,stroke:#1565c0,color:#102a43
    classDef methodNode fill:#a5d6a7,stroke:#2e7d32,color:#102a19
    classDef newMethod fill:#a5d6a7,stroke:#ef6c00,stroke-width:3px,color:#102a19
    classDef structureNode fill:#e0e0e0,stroke:#616161,color:#212121
    classDef newStructure fill:#e0e0e0,stroke:#ef6c00,stroke-width:3px,color:#212121
    class Runtime,App,Camera classNode
    class Cycle methodNode
    class Render,Validate newMethod
    class Standalone structureNode
    class Loop,Manual newStructure
```

လိမ္မော်ရောင် ဘောင်များသည် [Step 5](./05_texture_rendering.md) ထက် ထပ်တိုးထားသော အပိုင်းများဖြစ်သည်။ `XRCamera::RenderStereoDiagnostic()` သည် main app ၏ render loop ထဲမှ **scene cycle တစ်ခုတည်း** အတွင်း eye နှစ်ဖက်ကို `RenderStereo()` ဖြင့် render လုပ်ပြီး OpenGL texture ID များကို terminal တွင် ပြသည်။ Session (attempt) တစ်ခုအတွက် အောင်မြင်သည်ဖြစ်စေ မအောင်မြင်သည်ဖြစ်စေ တစ်ကြိမ်သာ ကြိုးစားသည် (`stereoRenderAttempted_`/`stereoRenderReady_` cache)။

Main loop ၏ `mjv_updateScene`/`mjr_render` ကို window ၏ main camera ဖြင့် frame တိုင်း refresh ပြန်လုပ်သောကြောင့် (`main.cc`) offscreen eye render ပြီးနောက် `mjr_setBuffer(mjFB_WINDOW, ...)` ကို ပြန်ခေါ်ရန် လိုအပ်သည် — မဟုတ်လျှင် status overlay/window content သည် offscreen buffer ထဲသို့ ရောက်သွားနိုင်သည်။

- `T` key (Test Stereo Rendering) ကိုနှိပ်ပြီး headset မပါဘဲ GUI window ၏ scene texture diagnostic ကို စမ်းနိုင်သည်။
- Step 5 ၏ သီးခြား `TextureRenderingDiagnostic` executable လည်း မပြောင်းလဲဘဲ ဆက်ရှိသည်။
- GUI scene ရှိ texture ကို OpenXR image သို့ copy မလုပ်သေးသလို GPU transfer synchronization၊ projection layer နှင့် head tracking မပါသေးပါ။ `xrEndFrame` သည် layer မပါသောကြောင့် headset ထဲ MuJoCo scene မပေါ်သေးပါ။ Camera pose နှင့် resolution သည် diagnostic အတွက် ပုံသေဖြစ်သည် (model ထဲက `xr_left_eye`/`xr_right_eye` camera)။

## $\color{red}{\text{Q1. VR headset မပါဘဲ run လို့ရသလား}}$

ရပါသည်။ `T` ကိုနှိပ်ပြီး headset မပါဘဲ GUI scene texture diagnostic စမ်းနိုင်သည်။ OpenXR session/swapchain cycle အတွက်မူ runtime၊ headset နှင့် GLX context လိုသည်။

## $\color{red}{\text{Q2. Build နှင့် run ဘယ်လိုလုပ်မလဲ}}$

```bash
# CLI
cd openxr_ws/mujoco/mujoco_openxr_step06_coordinated_stereo_rendering
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j8
```

```bash
# GUI
./build/MujocoOpenXR models/shapes.xml
```

`T` ကိုနှိပ်ပြီး terminal တွင် `[XRCamera] Coordinated Stereo Render SUCCESS` နှင့် eye နှစ်ဖက်၏ texture ID ကို စစ်ပါ။ Scene မရသေးလျှင် (model မတွေ့သေးလျှင်) scene အဆင်သင့်ဖြစ်သည်အထိ စောင့်သည်။ OpenXR session ကိုစမ်းရန် runtime နှင့် headset ချိတ်ပြီး `C`၊ ထို့နောက် `S` ကိုနှိပ်ပါ — session running ဖြစ်ချိန်တွင်လည်း stereo diagnostic ကို အလိုအလျောက် ကြိုးစားသည်။
