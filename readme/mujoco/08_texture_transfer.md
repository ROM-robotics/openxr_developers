# $\color{#00c853}{\text{Texture Transfer Diagnostic}}$

Project: [openxr_ws/mujoco/mujoco_openxr_step08_texture_transfer](../../openxr_ws/mujoco/mujoco_openxr_step08_texture_transfer)။

## $\color{red}{\text{Step 7 ထက် ထပ်တိုးထားသည်များ}}$

```mermaid
flowchart TD
    subgraph S7["Step 7 — ရှိပြီးသား"]
        Camera["XRCamera"] --> Render["Stereo render"] --> Validate["Eye texture validation"]
    end
    subgraph S8["Step 8 — ထပ်တိုး diagnostic"]
        Module["TextureBlit.cc (engine-agnostic OpenGL module)"]
        Save["OpenGL state သိမ်း (FBO/texture/scissor)"]
        FBO["Read နှင့် draw framebuffer ပြင်ဆင်"]
        Blit["Source eye image ကို scale လုပ်၍ blit"]
        Temp["512x512 temporary GL_RGBA8 texture"]
        Restore["State ပြန်ထားပြီး resources ရှင်း"]
        Module --> Save --> FBO --> Blit --> Temp --> Restore
    end
    Validate --> Module

    classDef classNode fill:#90caf9,stroke:#1565c0,color:#102a43
    classDef methodNode fill:#a5d6a7,stroke:#2e7d32,color:#102a19
    classDef newStructure fill:#e0e0e0,stroke:#ef6c00,stroke-width:3px,color:#212121
    class Camera classNode
    class Render,Validate methodNode
    class Module,Save,FBO,Blit,Temp,Restore newStructure
```

လိမ္မော်ရောင် ဘောင်များသည် [Step 7](./07_openGL_texture_validation.md) ထက် ထပ်တိုးထားသော အပိုင်းများဖြစ်သည်။ `texture_blit::TestFramebufferBlit()` ([TextureBlit.cc](../../openxr_ws/mujoco/mujoco_openxr_step08_texture_transfer/src/TextureBlit.cc)) သည်လည်း gz-harmonic version မှ **ဘာမှမပြောင်းဘဲ** တိုက်ရိုက် ကူးယူနိုင်သော pure-OpenGL module ဖြစ်သည်။ Stereo render နှင့် texture validation အောင်မြင်ပြီးနောက် left eye texture ၏ အမှန်တကယ် အရွယ်အစားမှ `512×512` temporary `GL_RGBA8` texture သို့ `GL_LINEAR` ဖြင့် တစ်ကြိမ် scale လုပ်ကူးသည် (`BlitTexture()` → `glBlitFramebuffer`)။ Framebuffer ပြည့်စုံမှုနှင့် OpenGL error ကို စစ်ပြီး `glFinish` ဖြင့် ပြီးဆုံးသည်အထိ စောင့်သည်။

Read/draw framebuffer၊ texture နှင့် `GL_SCISSOR_TEST` binding များကို ပြန်ထားသည်။ **ကန့်သတ်ချက်:** ဤအဆင့်သည် temporary texture သို့ diagnostic copy သာဖြစ်သည်။ OpenXR swapchain သို့ မကူးသေး၊ projection layer မပို့သေး၊ continuous rendering နှင့် head tracking မပါသေးပါ။

## $\color{red}{\text{Q1. VR headset မပါဘဲ run လို့ရသလား}}$

ရပါသည်။ `T` (Test Stereo Rendering) ဖြင့် one-shot texture validation နှင့် framebuffer blit ကို headset မပါဘဲ စမ်းနိုင်သည်။ OpenGL 3.0 နှင့် X11 display လိုသည်။ OpenXR session/swapchain cycle အတွက်မူ runtime၊ headset နှင့် GLX context လိုသည်။

## $\color{red}{\text{Q2. Build နှင့် run ဘယ်လိုလုပ်မလဲ}}$

```bash
# CLI
cd openxr_ws/mujoco/mujoco_openxr_step08_texture_transfer
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j8
```

```bash
# GUI
./build/MujocoOpenXR models/shapes.xml
```

`T` ကိုနှိပ်ပါ။ အောင်မြင်လျှင် status overlay တွင် `Framebuffer blit succeeded (diagnostic)` နှင့် terminal တွင် `[XRCamera] Framebuffer Blit SUCCESS` ပေါ်မည်။
