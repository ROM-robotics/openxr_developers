# $\color{#00c853}{\text{Render Copy to OpenXR}}$

Project: [openxr_ws/mujoco/mujoco_openxr_step09_render_copy_to_openxr](../../openxr_ws/mujoco/mujoco_openxr_step09_render_copy_to_openxr)။

## $\color{red}{\text{Step 8 ထက် ထပ်တိုးထားသည်များ}}$

```mermaid
flowchart TD
    subgraph S8["Step 8 — ရှိပြီးသား"]
        Camera["XRCamera"] --> Render["One shot stereo render"]
        Render --> Validate["Eye texture validation"]
        Validate --> Temp["Temporary texture blit diagnostic"]
    end
    subgraph S9["Step 9 — ထပ်တိုး copy"]
        Runtime["XRRuntime"]
        Frame["Wait နှင့် begin frame"]
        Ready{"shouldRender နှင့် validated eye textures ready"}
        Acquire["Eye တစ်ဖက်စီ acquire / wait"]
        Blit["texture_blit::BlitTexture — eye texture မှ XR image သို့"]
        Release["XR image release"]
        End["End frame — layer မပါ"]
        Runtime --> Frame --> Ready
        Ready -- "yes" --> Acquire --> Blit --> Release --> End
        Ready -- "no" --> End
    end
    Temp --> Ready

    classDef classNode fill:#90caf9,stroke:#1565c0,color:#102a43
    classDef methodNode fill:#a5d6a7,stroke:#2e7d32,color:#102a19
    classDef newMethod fill:#a5d6a7,stroke:#ef6c00,stroke-width:3px,color:#102a19
    classDef newStructure fill:#e0e0e0,stroke:#ef6c00,stroke-width:3px,color:#212121
    class Camera,Runtime classNode
    class Render,Validate,Temp methodNode
    class Frame,Acquire,Blit,Release,End newMethod
    class Ready newStructure
```

လိမ္မော်ရောင် ဘောင်များသည် [Step 8](./08_texture_transfer.md) ထက် ထပ်တိုးထားသော အပိုင်းများဖြစ်သည်။ `shouldRender` ဖြစ်ပြီး **validated** camera texture နှစ်ခုနှင့် swapchain များ ready ဖြစ်မှသာ (`XRCamera::GetLeftTextureId()`/`GetRightTextureId()` သည် validation အောင်မြင်မှသာ non-zero ပြန်ပေးသည်) eye တစ်ဖက်စီကို acquire → wait → `texture_blit::BlitTexture()` → release လုပ်သည်။ Runtime က ပေးသော swapchain texture ကို မဖျက်ပါ။

Swapchain ကို `GL_TEXTURE_2D` blit နှင့်ကိုက်ညီရန် **single sample** (`sampleCount = 1`) ဖြင့် ဖန်တီးအောင် `CreateColorSwapchains()` ကို ဤအဆင့်တွင် ပြင်ထားသည် (gz-harmonic reference အတိုင်း)။ Copy မအောင်မြင်လျှင် wait အောင်မြင်ခဲ့သော image ကို release လုပ်ရန် ကြိုးစားပြီး begin လုပ်ပြီးသား frame ကို end လုပ်ကာ error ပြသည်။ `XRRuntime::CopyStereoFrame()` သည် session ဖန်တီးစဉ် မှတ်ထားသော GLX context (`sessionContext_`) အတိုင်းသာ copy လုပ်မည်ဟု အတည်ပြုသည်။

**ကန့်သတ်ချက်:** Eye texture များကို session frame တိုင်း copy လုပ်သော်လည်း MuJoCo camera သည် one-shot diagnostic ဖြစ်သောကြောင့် image သည် static ဖြစ်သည်။ `xrEndFrame` သို့ projection layer မပို့သေးသဖြင့် headset ထဲ MuJoCo scene မပေါ်သေးပါ။

## $\color{red}{\text{Q1. VR headset မပါဘဲ run လို့ရသလား}}$

`T` ဖြင့် Step 8 temporary texture diagnostic ကို headset မပါဘဲ စမ်းနိုင်သည်။ **တကယ့် OpenXR swapchain သို့ copy** စမ်းရန် OpenXR runtime၊ headset နှင့် X11/GLX context လိုသည်။

## $\color{red}{\text{Q2. Build နှင့် run ဘယ်လိုလုပ်မလဲ}}$

```bash
# CLI
cd openxr_ws/mujoco/mujoco_openxr_step09_render_copy_to_openxr
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j8
```

```bash
# GUI
./build/MujocoOpenXR models/shapes.xml
```

VR မပါဘဲ စမ်းရန် `T` ကိုနှိပ်ပါ။ တကယ့် copy စမ်းရန် runtime နှင့် headset ကို ချိတ်ပြီး `C`၊ ထို့နောက် `S` ကို နှိပ်ပါ။ ပထမ stereo copy အောင်မြင်လျှင် status overlay တွင် `Stereo swapchain copy succeeded (diagnostic)` နှင့် terminal တွင် `Stereo swapchain copy SUCCESS` ပေါ်မည်။ Frame ၁၂၀ တိုင်း eye တစ်ဖက်စီ၏ source နှင့် XR texture ID ကို log ထုတ်သည်။
