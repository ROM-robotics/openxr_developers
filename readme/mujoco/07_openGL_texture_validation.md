# $\color{#00c853}{\text{OpenGL Stereo Texture Validation}}$

Project: [openxr_ws/mujoco/mujoco_openxr_step07_openGL_texture_validation](../../openxr_ws/mujoco/mujoco_openxr_step07_openGL_texture_validation)။

## $\color{red}{\text{Step 6 ထက် ထပ်တိုးထားသည်များ}}$

```mermaid
flowchart TD
    subgraph S6["Step 6 — ရှိပြီးသား"]
        Camera["XRCamera class"] --> Render["Coordinated stereo render"]
        Render --> IDs["App ပိုင် eye texture IDs"]
    end
    subgraph S7["Step 7 — ထပ်တိုး validation"]
        Module["TextureValidation.cc (engine-agnostic OpenGL module)"]
        Save["လက်ရှိ GL_TEXTURE_2D binding သိမ်းခြင်း"]
        Check["glIsTexture / eye တစ်ဖက်စီ bind"]
        Query["Width / height / internal format စစ်ခြင်း"]
        Restore["ယခင် binding ပြန်ထားခြင်း"]
        Module --> Save --> Check --> Query --> Restore
    end
    IDs --> Module

    classDef classNode fill:#90caf9,stroke:#1565c0,color:#102a43
    classDef methodNode fill:#a5d6a7,stroke:#2e7d32,color:#102a19
    classDef newMethod fill:#a5d6a7,stroke:#ef6c00,stroke-width:3px,color:#102a19
    classDef structureNode fill:#e0e0e0,stroke:#616161,color:#212121
    classDef newStructure fill:#e0e0e0,stroke:#ef6c00,stroke-width:3px,color:#212121
    class Camera classNode
    class Render methodNode
    class IDs structureNode
    class Module,Save,Check,Query,Restore newStructure
```

လိမ္မော်ရောင် ဘောင်များသည် [Step 6](./06_coordinated_stereo_rendering.md) ထက် ထပ်တိုးထားသော အပိုင်းများဖြစ်သည်။ `texture_validation::ValidateStereoTextures()` ([TextureValidation.cc](../../openxr_ws/mujoco/mujoco_openxr_step07_openGL_texture_validation/src/TextureValidation.cc)) သည် GL texture ID နှစ်ခုကိုသာ parameter အဖြစ်ယူသော pure-OpenGL function ဖြစ်သောကြောင့် gz-harmonic ၏ version မှ **ဘာမှမပြောင်းဘဲ** တိုက်ရိုက် ကူးယူနိုင်သည် — OpenXR/MuJoCo/Gazebo မည်သည့် engine နှင့်မျှ မသက်ဆိုင်ပါ။

Stereo render အောင်မြင်ပြီးနောက် current OpenGL context တွင် eye တစ်ဖက်စီ၏ texture object၊ `GL_TEXTURE_2D` target၊ အရွယ်အစားနှင့် internal format ကို စစ်သည်။ အောင်မြင်သည်ဖြစ်စေ validation အတွင်း error ဖြစ်သည်ဖြစ်စေ ယခင် texture binding ကို ပြန်ထားသည်။ Scene တစ်ခုအတွက် validation ကို တစ်ကြိမ်သာ ကြိုးစားသည် (`textureValidationAttempted_` cache)။

ဤစစ်ဆေးမှုသည် texture object နှင့် metadata ကိုသာ အတည်ပြုသည်။ Pixel content မှန်ကန်မှု (ယင်းကို [step05](./05_texture_rendering.md) ၏ standalone diagnostic က သီးခြားစစ်ပြီးသားဖြစ်သည်)၊ OpenXR image သို့ copy နှင့် GPU synchronization ကို မအာမခံပါ။ Composition layer မပို့သေးသောကြောင့် headset ထဲ MuJoCo scene မပေါ်သေးပါ။

## $\color{red}{\text{Q1. VR headset မပါဘဲ run လို့ရသလား}}$

ရပါသည်။ `T` (Test Stereo Rendering) ဖြင့် texture validation ကို headset မပါဘဲ စမ်းနိုင်သည်။ OpenXR session/swapchain cycle အတွက်မူ runtime၊ headset နှင့် GLX context လိုသည်။

## $\color{red}{\text{Q2. Build နှင့် run ဘယ်လိုလုပ်မလဲ}}$

```bash
# CLI
cd openxr_ws/mujoco/mujoco_openxr_step07_openGL_texture_validation
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j8
```

```bash
# GUI
./build/MujocoOpenXR models/shapes.xml
```

`T` ကိုနှိပ်ပါ။ အောင်မြင်လျှင် terminal တွင် `Left Eye`/`Right Eye` တို့၏ texture ID၊ size (`1024x1024`)၊ format နှင့် `Stereo Textures Validated` ကို ပြမည်။ OpenXR session running ဖြစ်ချိန်တွင်လည်း validation ကို အလိုအလျောက် ကြိုးစားသည်။
