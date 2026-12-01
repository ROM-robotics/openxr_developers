# $\color{#00c853}{\text{OpenXR Swapchain Image Acquire}}$

Project: [openxr_ws/mujoco/mujoco_openxr_step04_swapchainImageAcquire](../../openxr_ws/mujoco/mujoco_openxr_step04_swapchainImageAcquire)။

## $\color{red}{\text{Step 3 ထက် ထပ်တိုးထားသည်များ}}$

```mermaid
flowchart TD
    subgraph S3["Step 3 — ရှိပြီးသား"]
        Runtime["XRRuntime class"] --> Create["CreateColorSwapchains"]
        Runtime --> Frame["RenderFrame"]
        Frame --> Begin["xrWaitFrame / xrBeginFrame"]
    end
    subgraph S4["Step 4 — ထပ်တိုး"]
        Check{"shouldRender နှင့် swapchain ready"}
        Cycle["ProcessSwapchainImages (test mode)"]
        Acquire["Eye တစ်ဖက်စီအတွက် xrAcquireSwapchainImage"]
        Wait["xrWaitSwapchainImage"]
        Release["xrReleaseSwapchainImage"]
        Cycle --> Acquire --> Wait --> Release
        Begin --> Check
        Check -- "ဟုတ်" --> Cycle
        Check -- "မဟုတ်" --> End["xrEndFrame / layer မပါ"]
        Release --> End
    end

    classDef classNode fill:#90caf9,stroke:#1565c0,color:#102a43
    classDef methodNode fill:#a5d6a7,stroke:#2e7d32,color:#102a19
    classDef newMethod fill:#a5d6a7,stroke:#ef6c00,stroke-width:3px,color:#102a19
    classDef newStructure fill:#e0e0e0,stroke:#ef6c00,stroke-width:3px,color:#212121
    class Runtime classNode
    class Create,Frame methodNode
    class Cycle newMethod
    class Check,Acquire,Wait,Release,End newStructure
```

လိမ္မော်ရောင် ဘောင်များသည် [Step 3](./03_create_swapchain.md) ထက် ထပ်တိုးထားသော အပိုင်းများဖြစ်သည်။ `shouldRender` မှန်ပြီး swapchain အဆင်သင့်ဖြစ်သော frame တိုင်း eye တစ်ဖက်စီ၏ image ကို acquire၊ wait၊ release အစဉ်လိုက် လုပ်သည် (`XRRuntime::ProcessSwapchainImages(nullptr)`)။ Frame ၁၂၀ တိုင်း image index နှင့် runtime ပိုင် OpenGL texture ID ကို terminal တွင် ပြသည်။

ဤအဆင့်တွင် texture ထဲသို့ MuJoCo scene ကို မရေးသေးပါ။ `xrEndFrame` သို့ composition layer မပို့သေးသောကြောင့် headset ထဲတွင် scene မပေါ်သေးပါ။ Acquire၊ wait သို့မဟုတ် release မအောင်မြင်လျှင် error ကို status overlay/terminal တွင် ပြပြီး session ကို ရပ်ရန် တောင်းဆိုသည်။ Wait သည် `XR_INFINITE_DURATION` သုံးသောကြောင့် runtime မတုံ့ပြန်လျှင် render loop စောင့်နေနိုင်သည်။

## $\color{red}{\text{Q1. VR headset မပါဘဲ run လို့ရသလား}}$

Window ကို ဖွင့်နိုင်သော်လည်း အမှန်တကယ် image acquire/wait/release ကို စမ်းရန် OpenXR runtime၊ headset နှင့် GLX context လိုသည်။

## $\color{red}{\text{Q2. Build နှင့် run ဘယ်လိုလုပ်မလဲ}}$

```bash
# CLI
cd openxr_ws/mujoco/mujoco_openxr_step04_swapchainImageAcquire
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j8
```

```bash
# GUI
./build/MujocoOpenXR models/shapes.xml
```

`C`၊ ထို့နောက် `S` ကိုနှိပ်ပါ။ Session running ဖြစ်ပြီး `shouldRender` မှန်ပါက terminal တွင် `[XRRuntime] Eye 0 acquired image` နှင့် `Eye 1 acquired image` log များကို frame ၁၂၀ တိုင်း ကြည့်နိုင်သည်။
