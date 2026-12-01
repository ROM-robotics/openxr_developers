# $\color{#00c853}{\text{OpenXR Stereo Swapchain ဖန်တီးခြင်း}}$

Project: [openxr_ws/mujoco/mujoco_openxr_step03_create_swapchain](../../openxr_ws/mujoco/mujoco_openxr_step03_create_swapchain)။

## $\color{red}{\text{Step 2 ထက် ထပ်တိုးထားသည်များ}}$

```mermaid
flowchart TD
    subgraph S2["Step 2 — ရှိပြီးသား"]
        Camera["XRCamera class"] --> Find["FindScene / CreateStereoCameras"]
        Runtime["XRRuntime class"] --> Inspect["InspectViewConfiguration"]
    end
    subgraph S3["Step 3 — ထပ်တိုး"]
        Create["CreateColorSwapchains"]
        Select["sRGB RGBA8 ဦးစားပေး၊ RGBA8 ကို fallback"]
        Left["Left eye swapchain"]
        Right["Right eye swapchain"]
        Images["Runtime ပိုင် OpenGL texture IDs"]
        Cleanup["DestroyColorSwapchains"]
        Create --> Select --> Left
        Select --> Right
        Left --> Images
        Right --> Images
        Left --> Cleanup
        Right --> Cleanup
    end
    Inspect --> Create

    classDef classNode fill:#90caf9,stroke:#1565c0,color:#102a43
    classDef methodNode fill:#a5d6a7,stroke:#2e7d32,color:#102a19
    classDef newMethod fill:#a5d6a7,stroke:#ef6c00,stroke-width:3px,color:#102a19
    classDef newStructure fill:#e0e0e0,stroke:#ef6c00,stroke-width:3px,color:#212121
    class Camera,Runtime classNode
    class Find,Inspect methodNode
    class Create,Cleanup newMethod
    class Select,Left,Right,Images newStructure
```

လိမ္မော်ရောင် ဘောင်များသည် [Step 2](./02_rendering.md) ထက် ထပ်တိုးထားသော အပိုင်းများဖြစ်သည်။ `XRRuntime::CreateColorSwapchains()` သည် gz-harmonic version နှင့် logic တူညီစွာ ပြန်ရေးထားသည် — `QueryStereoViews()`/`QuerySwapchainFormats()` helper နှစ်ခု ထုတ်ယူပြီး view count 2 ခုနှင့် sRGB (`0x8c43`) သို့မဟုတ် RGBA8 (`0x8058`) format ကို ရွေးချယ်သည်။ Swapchain တစ်ခုစီကို recommended width/height/sample count ဖြင့် `xrCreateSwapchain` ခေါ်ပြီး `xrEnumerateSwapchainImages` ဖြင့် runtime ပိုင် OpenGL texture ID များကို ရယူသည်။

Swapchain image များကို enumerate လုပ်သော်လည်း MuJoCo eye texture ကို copy/render မလုပ်သေးသလို composition layer လည်း မပို့သေးပါ။ ထို့ကြောင့် headset ထဲ MuJoCo scene မပေါ်သေးပါ။ Texture များကို OpenXR runtime ကသာ ပိုင်ဆိုင်သည်။

## $\color{red}{\text{Q1. VR headset မပါဘဲ run လို့ရသလား}}$

Window ကို ဖွင့်နိုင်သော်လည်း swapchain ဖန်တီးခြင်းကို စမ်းရန် OpenXR runtime၊ headset နှင့် GLX context လိုသည်။

## $\color{red}{\text{Q2. Build နှင့် run ဘယ်လိုလုပ်မလဲ}}$

```bash
# CLI
cd openxr_ws/mujoco/mujoco_openxr_step03_create_swapchain
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j8
```

```bash
# GUI
./build/MujocoOpenXR models/shapes.xml
```

`C`၊ ထို့နောက် `S` ကိုနှိပ်ပါ။ Swapchain ဖန်တီးမအောင်မြင်လျှင် status overlay တွင် error ပြပြီး session ကို ရပ်ရန်တောင်းဆိုသည်။ အောင်မြင်လျှင် terminal တွင် eye တစ်ဖက်စီ၏ resolution၊ image count နှင့် format ကို ကြည့်နိုင်သည်။
