# $\color{#00c853}{\text{OpenXR Stereo Projection Layer Submission}}$

Project: [openxr_ws/mujoco/mujoco_openxr_step10_stereo_projection_layer_submission](../../openxr_ws/mujoco/mujoco_openxr_step10_stereo_projection_layer_submission)။

## $\color{red}{\text{Step 9 ထက် ထပ်တိုးထားသည်များ}}$

```mermaid
flowchart TD
    subgraph S9["Step 9 — ရှိပြီးသား"]
        Camera["One shot stereo camera textures"]
        Frame["Wait နှင့် begin frame"]
        Copy["Eye နှစ်ဖက် acquire wait copy release"]
        Camera --> Copy
        Frame --> Copy
    end
    subgraph S10["Step 10 — ထပ်တိုး submission"]
        Runtime["XRRuntime"]
        Blend["Opaque blend mode support စစ် (Initialize ထဲ)"]
        Locate["LocateStereoViews — predicted display time ဖြင့်"]
        Valid{"Position/orientation valid"}
        Projection["Eye pose/FOV + swapchain နှစ်ခု ချိတ်"]
        Layer["XrCompositionLayerProjection တစ်ခု"]
        End["End frame နှင့် layer submit"]
        Empty["Layer မပါဘဲ end frame"]
        Runtime --> Blend --> Locate --> Valid
        Projection --> Layer --> End
        Valid -- "invalid/unavailable" --> Empty
    end
    Frame --> Locate
    Valid -- "valid" --> Copy
    Copy -- "နှစ်ဖက်လုံး အောင်မြင်" --> Projection

    classDef classNode fill:#90caf9,stroke:#1565c0,color:#102a43
    classDef methodNode fill:#a5d6a7,stroke:#2e7d32,color:#102a19
    classDef newMethod fill:#a5d6a7,stroke:#ef6c00,stroke-width:3px,color:#102a19
    classDef newStructure fill:#e0e0e0,stroke:#ef6c00,stroke-width:3px,color:#212121
    class Runtime classNode
    class Frame,Copy methodNode
    class Camera structureNode
    class Blend,Locate,Projection,End,Empty newMethod
    class Valid,Layer newStructure
```

လိမ္မော်ရောင် ဘောင်များသည် [Step 9](./09_render_copy_to_openxr.md) ထက် ထပ်တိုးထားသော အပိုင်းများဖြစ်သည်။ `XRRuntime::Initialize()` သည် primary stereo အတွက် `XR_ENVIRONMENT_BLEND_MODE_OPAQUE` ကို runtime ကsupport လုပ်ကြောင်း အရင်စစ်သည် (`xrEnumerateEnvironmentBlendModes`)။ `shouldRender` ဖြစ်ပြီး camera textures/swapchains ready လျှင် `LocateStereoViews()` က predicted display time နှင့် local reference space ဖြင့် `xrLocateViews` ခေါ်သည်။

Position/orientation **valid** ဖြစ်သော view နှစ်ခုရပြီး eye နှစ်ဖက်လုံး copy/release အောင်မြင်မှ view တစ်ဖက်စီ၏ pose၊ FOV နှင့် သီးခြား swapchain ကို `XrCompositionLayerProjection` တစ်ခုထဲထည့်၍ `xrEndFrame` သို့ ပို့သည် (`layerCount = 1`၊ view 2 ခုပါသော projection layer တစ်ခု)။

Tracking မရသော frame သို့မဟုတ် texture မရသေးသော frame ကို layer မပါဘဲ end လုပ်သည်။ Tracking ပြန်ရလျှင် ထပ် submit လုပ်သည်။ Locate/copy/release error ဖြစ်လျှင်လည်း begin လုပ်ပြီးသား frame ကို end လုပ်ရန် ကြိုးစားပြီး session stop တောင်းသည်.

**ကန့်သတ်ချက်:** One-shot MuJoCo camera image ကို frame တိုင်း ပြန်တင်သည့် diagnostic ဖြစ်သည်။ OpenXR pose ကို layer အတွက်သာ သုံးပြီး MuJoCo camera သို့ မချိတ်သေးပါ။ Camera FOV/projection နှင့် headset FOV လည်း မကိုက်ညီသေးသဖြင့် head motion၊ depth နှင့် distortion သည် မှန်ကန်မည်မဟုတ်ပါ။

**သတိ:** Static image နှင့် မကိုက်ညီသော head motion ကြောင့် မအီမသာ ဖြစ်နိုင်သည်။ အန္တရာယ်ကင်းသောနေရာတွင် ထိုင်၍ ခဏသာ စမ်းပါ။ မအီမသာဖြစ်လျှင် ချက်ချင်းရပ်ပါ။

## $\color{red}{\text{Q1. VR headset မပါဘဲ run လို့ရသလား}}$

`T` ဖြင့် temporary texture diagnostic ကို စမ်းနိုင်သည်။ တကယ့် headset ပေါ် projection မြင်ရန် opaque blend mode ကို support လုပ်သော OpenXR runtime၊ headset နှင့် X11/GLX context လိုသည်။

## $\color{red}{\text{Q2. Build နှင့် run ဘယ်လိုလုပ်မလဲ}}$

```bash
# CLI
cd openxr_ws/mujoco/mujoco_openxr_step10_stereo_projection_layer_submission
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j8
```

```bash
# GUI
./build/MujocoOpenXR models/shapes.xml
```

VR မပါဘဲ `T` ကို စမ်းနိုင်သည်။ တကယ့် projection အတွက် runtime နှင့် headset ကို ချိတ်ပြီး `C`၊ ထို့နောက် `S` ကို နှိပ်ပါ။ ပထမ successful `xrEndFrame` နောက် status overlay တွင် `Stereo projection layer submitted (diagnostic)` ပေါ်မည်။ Frame ၁၂၀ တိုင်း terminal တွင် view positions နှင့် `Submitted layers` ကို ပြသည်။ Submit success သည် headset တွင် image မှန်ကန်စွာ မြင်ရကြောင်း အာမခံချက်မဟုတ်ပါ။
