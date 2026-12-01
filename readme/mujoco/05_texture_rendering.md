# $\color{#00c853}{\text{MuJoCo Stereo Texture Rendering Diagnostic}}$

Project: [openxr_ws/mujoco/mujoco_openxr_step05_texture_rendering](../../openxr_ws/mujoco/mujoco_openxr_step05_texture_rendering)။

## $\color{red}{\text{Step 4 ထက် ထပ်တိုးထားသည်များ}}$

```mermaid
flowchart TD
    subgraph S4["Step 4 — ရှိပြီးသား GUI app"]
        App["MujocoOpenXR class"] --> Camera["XRCamera class"]
        Camera --> Discovery["xr_left_eye/xr_right_eye camera id ရှာဖွေခြင်း"]
        App --> Runtime["XRRuntime class"]
        Runtime --> Cycle["OpenXR image acquire / wait / release"]
        Cycle --> Empty["Layer မပါသော frame"]
    end
    subgraph S5["Step 5 — သီးခြား diagnostic process"]
        Diagnostic["TextureRenderingDiagnostic executable"]
        Owned["Diagnostic ပိုင် model (diagnostic_scene.xml)"]
        Fixed["mjCAMERA_FIXED ဖြင့် eye တစ်ခုစီ render"]
        Offscreen["mjr_setBuffer(OFFSCREEN) → mjr_render → mjr_readPixels"]
        Upload["glTexSubImage2D — app ပိုင် GL_TEXTURE_2D သို့"]
        Verify["Texture ID နှင့် center pixel/eye-difference စစ်ဆေးခြင်း"]
        Diagnostic --> Owned --> Fixed --> Offscreen --> Upload --> Verify
    end
    Discovery -. "GUI window ၏ scene ကို nested render မလုပ်" .-> Blocked["သီးခြား process ဖြင့် isolate ထားသည်"]

    classDef classNode fill:#90caf9,stroke:#1565c0,color:#102a43
    classDef methodNode fill:#a5d6a7,stroke:#2e7d32,color:#102a19
    classDef newMethod fill:#a5d6a7,stroke:#ef6c00,stroke-width:3px,color:#102a19
    classDef structureNode fill:#e0e0e0,stroke:#616161,color:#212121
    classDef newStructure fill:#e0e0e0,stroke:#ef6c00,stroke-width:3px,color:#212121
    class App,Camera,Runtime classNode
    class Discovery,Cycle methodNode
    class Fixed,Offscreen,Upload,Verify newMethod
    class Empty,Blocked structureNode
    class Diagnostic,Owned newStructure
```

လိမ္မော်ရောင် ဘောင်များသည် [Step 4](./04_swapchain_image_acquire.md) ထက် ထပ်တိုးထားသော အပိုင်းများဖြစ်သည်။

### $\color{cyan}{\text{Eye rendering ဒီဇိုင်း ဆုံးဖြတ်ချက်}}$

Gazebo/Ogre2 တွင် camera object တစ်ခုစီသည် runtime ၌ သီးခြား render texture ပိုင်ဆိုင်သော်လည်း MuJoCo ၏ `mjvScene` သည် built-in stereo camera slot နှစ်ခု (`scn.camera[0]`/`scn.camera[1]`) ကိုသာ ပေးသည်။ ယင်းကို manual pose override (position/forward/up ကို တိုက်ရိုက်ရေး) ဖြင့် စမ်းရာ frustum shear ကြောင့် camera center ကွာသွားသော bug တွေ့ခဲ့သည်။ ထို့ကြောင့် ပိုတည်ငြိမ်သော **MuJoCo public camera API** ကို ရွေးခဲ့သည် — [models/diagnostic_scene.xml](../../openxr_ws/mujoco/mujoco_openxr_step05_texture_rendering/models/diagnostic_scene.xml) ထဲ `xr_left_eye`/`xr_right_eye` ကို `<camera pos="..." xyaxes="..." fovy="..."/>` ဖြင့် pre-author လုပ်ထားပြီး `mjvCamera.type = mjCAMERA_FIXED` + `fixedcamid` ဖြင့်သာ render သည်။ MJCF ၏ `xyaxes` convention (local −Z ဖက်ကိုကြည့်၊ local +Y က up) ကို အခြေခံ၍ eye pose ကို တွက်ထားသည်။

Render pipeline (`XRCamera::RenderEye`):
1. `mjv_updateScene(..., &fixedCamera, ..., scene)` — MuJoCo ကိုယ်တိုင် camera pose/frustum ကို သတ်မှန်စွာ တွက်ပေးသည်။
2. `mjr_setBuffer(mjFB_OFFSCREEN, context)` + `mjr_resizeOffscreen(1024, 1024, context)`။
3. `mjr_render(viewport, scene, context)` → `mjr_readPixels()` ဖြင့် CPU buffer သို့ ဖတ်သည်။
4. `glTexSubImage2D` ဖြင့် app ပိုင် `GL_TEXTURE_2D` object (left/right, `EnsureTextures()` က တစ်ကြိမ်သာ ဖန်တီး) ထဲ ကူးထည့်သည်။

ဤနည်းလမ်းသည် CPU round-trip ပါသော်လည်း steps 07-11 တွင် လိုအပ်မည့် "stable GL_TEXTURE_2D object" အာမခံချက်ကို ပေးသည် (texture validation/blit/OpenXR copy အားလုံးက plain `GL_TEXTURE_2D` ကို ယူဆထားသည်)။

### $\color{cyan}{\text{Standalone diagnostic}}$

[TextureRenderingDiagnostic.cc](../../openxr_ws/mujoco/mujoco_openxr_step05_texture_rendering/src/TextureRenderingDiagnostic.cc) သည် GLFW invisible window + သီးခြား model (`diagnostic_scene.xml`၊ emissive material ပါသော blue box) ဖြင့် stereo render လုပ်ပြီး:
- Left/right texture ID နှစ်ခု ကွဲပြားမှန်း၊
- Center pixel က box color (blue channel မြင့်) ဟုတ်မဟုတ်၊
- Left/right pixel buffer နှစ်ခု မတူညီမှန်း (eye offset အလုပ်လုပ်ကြောင်း သက်သေပြရန်)

ကို စစ်ဆေးသည်။ GUI app (`MujocoOpenXR.cc`) ကိုမူ ဤအဆင့်တွင် မပြောင်းလဲသေးပါ — Step 4 ၏ camera discovery နှင့် swapchain image cycle ကိုသာ ဆက်ထိန်းသည်။

## $\color{red}{\text{Q1. VR headset မပါဘဲ run လို့ရသလား}}$

ရပါသည်။ Standalone diagnostic နှင့် GUI app နှစ်ခုလုံးအတွက် OpenGL + X11 display လိုသော်လည်း VR headset မလိုပါ။ OpenXR session/swapchain cycle အတွက်မူ runtime၊ headset နှင့် GLX context လိုသည်။

## $\color{red}{\text{Q2. Build နှင့် run ဘယ်လိုလုပ်မလဲ}}$

```bash
# CLI
cd openxr_ws/mujoco/mujoco_openxr_step05_texture_rendering
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j8
ctest --test-dir build --output-on-failure
```

```bash
# CLI
./build/TextureRenderingDiagnostic models/diagnostic_scene.xml
```

အောင်မြင်လျှင် `[TextureDiagnostic] Stereo texture rendering verified` ကို terminal တွင် ပြမည်။ Display မရှိလျှင် CTest သည် `SKIP_RETURN_CODE 77` ဖြင့် skipped ပြမည်။

```bash
# GUI
./build/MujocoOpenXR models/shapes.xml
```
