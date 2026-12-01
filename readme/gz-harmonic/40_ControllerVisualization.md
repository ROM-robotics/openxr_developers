# $\color{#00c853}{\text{Step 40 Controller Visualization}}$

Project: [openxr_ws/gz-harmonic/gazebo_openxr_step40_Controller_Visualization](../../openxr_ws/gz-harmonic/gazebo_openxr_step40_Controller_Visualization)။
Step 13 ([13_ControllerDetection&Action.md](./13_ControllerDetection&Action.md)) ကို ကူးယူပြီး ဆက်လုပ်ထားသည်။ Step 13 မူရင်းကို မပြင်ပါ။

## $\color{red}{\text{ရည်ရွယ်ချက်}}$

Quest controller နှစ်ဖက်ကို Gazebo world ထဲတွင် virtual controller နှင့် aim ray အဖြစ် မြင်ရစေသည်။ Object ရွေးခြင်း (Step 41) နှင့် grab/move (Step 42) ကို မလုပ်သေးပါ။ Controller position မှန်မှန်ကန်ကန် ပြနေမှ Step 41 သို့ ဆက်သွားမည်။

## $\color{red}{\text{Step 13 ထက် ထပ်တိုးထားသည်များ}}$

```mermaid
flowchart TD
    Input["XRInput - grip aim trigger"]
    Mapper["XRControllerMapper - OpenXR မှ Gazebo world"]
    Camera["XRCamera - TrackingToWorld"]
    Renderer["XRControllerRenderer - visual နှင့် ray"]
    Scene["Gazebo OGRE2 scene"]
    Eyes["Stereo eye cameras"]
    Input --> Mapper
    Camera --> Mapper
    Mapper --> Renderer --> Scene --> Eyes
    classDef cls fill:#1e66f5,color:#ffffff
    classDef fn fill:#a6e3a1,color:#000000
    classDef st fill:#9ca3af,color:#000000
    class Input,Camera,Renderer cls
    class Mapper fn
    class Scene,Eyes st
```

- [XRControllerMapper.hh](../../openxr_ws/gz-harmonic/gazebo_openxr_step40_Controller_Visualization/include/XRControllerMapper.hh) — controller pose ကို `XRPoseConverter` ဖြင့် Gazebo FLU သို့ပြောင်းပြီး `worldAnchor * neutralTracking^-1` ကို ပေါင်းသည်။ ဤ transform ကို eye camera များလည်း သုံးသောကြောင့် recenter လုပ်လျှင် headset၊ controller နှင့် world တို့ အတူတူ ရွှေ့သည်။
- [XRControllerRenderer.hh](../../openxr_ws/gz-harmonic/gazebo_openxr_step40_Controller_Visualization/include/XRControllerRenderer.hh) — hand တစ်ဖက်လျှင် body box၊ ray box (2 m) နှင့် tip sphere ကို scene ထဲတွင် ဖန်တီးသည်။ ဘယ်လက်ကို အပြာ၊ ညာလက်ကို လိမ္မော်ရောင်ဖြင့်ပြသည်။ Trigger 0.5 နှင့်အထက်တွင် ray ကို အဝါရောင်ပြောင်းသည်။
- [XRCamera.cc](../../openxr_ws/gz-harmonic/gazebo_openxr_step40_Controller_Visualization/src/XRCamera.cc) — eye render မတိုင်မီ controller visual များကို update လုပ်သည်။ `TrackingToWorld()`, `SetControllerStates()`, `HideControllers()` ကို ထည့်ထားသည်။
- Grip သို့မဟုတ် aim pose invalid ဖြစ်လျှင် သက်ဆိုင်ရာ visual ကို ဝှက်သည်။ Head tracking ပျောက်လျှင် controller နှစ်ဖက်လုံးကို ဝှက်သည်။
- [config/gui.config](../../openxr_ws/gz-harmonic/gazebo_openxr_step40_Controller_Visualization/config/gui.config) — Gazebo ၏ default GUI config အပေါ်တွင် `GazeboOpenXR` plugin ကို floating panel အဖြစ် ထည့်ထားသည်။ ထို့ကြောင့် plugin ကို manual ထည့်စရာမလိုတော့ပါ။

## $\color{red}{\text{Run နည်း}}$

```bash
# build
cd /home/mr_robot/Desktop/Git/openxr_developers/openxr_ws/gz-harmonic/gazebo_openxr_step40_Controller_Visualization
. "../../bash/. bash_vr_example"
bbvr
```

```bash
# WiVRn ကိုဖွင့်ပြီး Quest ကို ချိတ်ပါ
fp_run
```

```bash
# GUI - Gazebo ဖွင့်လျှင် Gazebo OpenXR plugin ပါလာမည်
gg
```

`gg` သည် `config/gui.config` ကို သုံးသောကြောင့် plugin ကို auto load လုပ်သည်။ `actor.sdf` သည် လက်ရှိ directory တွင်မရှိလျှင် `/home/mr_robot/we_work_with_models/actor.sdf` ကိုသုံးသည်။ အခြား world သုံးလိုလျှင် `GZ_VR_WORLD=path/to/world.sdf gg` ဟုခေါ်ပါ။ ထို့နောက် `Start VR Session` ကိုနှိပ်ပြီး headset ကို တပ်ပါ။

Controller log ကိုသာကြည့်လိုလျှင်:

```bash
# CLI
gg 2>&1 | grep --line-buffered -E '^\[XRInput\]|^\[XRController\]'
```

## $\color{red}{\text{စမ်းသပ်မှု}}$

```bash
ctest --test-dir build --output-on-failure
```

- `XRControllerMapperTest` — OpenXR မှ Gazebo သို့ ပြောင်းခြင်း၊ recenter လုပ်ထားသော head pose ၏ ရှေ့ 1 m ရှိ controller သည် anchor ၏ ရှေ့ 1 m တွင် ကျခြင်း၊ invalid pose နှင့် alignment မရသေးသည့်အခြေအနေတွင် ဝှက်ခြင်းတို့ကို စစ်သည်။
- `XRControllerRendererTest` — OGRE2 scene ထဲတွင် controller ကို တကယ် render လုပ်ပြီး eye image အလယ်ရှိ pixel သည် ဘယ်လက်အရောင် (အပြာ) ဖြစ်ကြောင်း၊ tracking ပျောက်လျှင် အနက်ရောင်ပြန်ဖြစ်ကြောင်း၊ `HideControllers()` နှင့် `Reset()` တို့ကို စစ်သည်။
- ctest 7 ခုလုံး pass ဖြစ်သည်။

## $\color{red}{\text{Live စမ်းသပ်မှုတွင် တွေ့ရှိချက်}}$

- Gazebo ကို `gg` ကဲ့သို့ `--gui-config` ဖြင့်ဖွင့်ရာ `Loaded plugin [GazeboOpenXR]` log ပေါ်ပြီး panel ပါလာသည်ကို အတည်ပြုထားသည်။
- ပထမဆုံး run တွင် `OpenGL error during before texture validation: 0x505` ကြောင့် session မအောင်မြင်ခဲ့ပါ။ Step 13 build နှင့်လည်း အတူတူဖြစ်သောကြောင့် Step 40 code ကြောင့်မဟုတ်ပါ။
- အကြောင်းရင်းမှာ kernel NVIDIA driver `580.196.11` နှင့် WiVRn flatpak ၏ GL runtime `580.178.04` မကိုက်ခြင်းဖြစ်ပြီး WiVRn dashboard က `MesaLlvmpipe` သို့ ကျသွားသည်။ `org.freedesktop.Platform.GL.nvidia-580-196-11` နှင့် `GL32` runtime ကို ထည့်ပြီး WiVRn ကို ပြန်ဖွင့်လိုက်သောအခါ dashboard သည် `NvidiaProprietary` ကိုသုံးပြီး error မပေါ်တော့ပါ။
- NVIDIA driver ကို update လုပ်တိုင်း flatpak runtime ကိုလည်း တူညီသော version ဖြင့် update လုပ်ရန် လိုသည်။

```bash
# NVIDIA driver version နှင့် flatpak runtime ကိုက်မကိုက် စစ်ရန်
cat /proc/driver/nvidia/version | head -1
flatpak list --runtime | grep nvidia
```

## $\color{red}{\text{ဆက်လုပ်ရန်}}$

- Step 41: aim ray နှင့် object ကို ရွေးခြင်း — [41_ObjectSelection.md](./41_ObjectSelection.md) တွင် ပြီးစီးပြီ။
- Step 42: grip button ထည့်ပြီး grab, move, release လုပ်ခြင်း။

## $\color{red}{\text{Quest live စမ်းသပ်မှုမှ ထပ်တိုးပြင်ဆင်ချက်များ}}$

- Controller နှစ်ဖက်လုံး Quest ထဲတွင် မြင်ရပြီး လက်ရွှေ့လျှင်လိုက်ကာ ray မှန်ကြောင်း user က အတည်ပြုသည်။
- Upside down: neutral pose ကို position နှင့် yaw သာသုံးအောင်ပြင်ထားသည်။ Pitch/roll မပါသဖြင့် headset ကို မတပ်ခင် လှန်ကိုင်ထားစဉ် origin မှတ်မိလည်း world မစောင်းတော့ပါ။
- ပြတ်လိုက်ပေါ်လိုက်နှင့် 2D flat: Quest 3S ကို USB 2.0 adb tether (`wivrn+tcp://127.0.0.1:9757`) ဖြင့် dashboard က auto ချိတ်ထားခြင်းကြောင့်ဖြစ်ပြီး USB ဖြုတ်ကာ Wi-Fi ဖြင့်ချိတ်လျှင် ပြေလည်သည်။ WiVRn dashboard တွင် `Running` ကိုဖွင့်မှ Quest app မှာ PC server ပေါ်သည်။
- အနားတွင် အမည်းစွန်းမြင်ရခြင်း: FOV tangent ကို 15% ပိုကျယ်အောင် render လုပ်ပြီး layer တွင်လည်း တူညီသော FOV ဖြင့်တင်သည်။
- Debug env var: `GZ_OPENXR_REFRESH_HZ` (default 90)၊ `GZ_OPENXR_FOV_OVERSCAN` (default 0.15၊ 0 ဖြင့်ပိတ်)၊ `GZ_OPENXR_DUMP_DIR` (frame 300 ၏ eye image ကို PPM သိမ်း)။
- `appHz` သည် 60 Hz ဝန်းကျင်တွင်သာ ရှိပြီး display 90 Hz ထက်နိမ့်သည်။ VR loop ကို Gazebo GUI render event နှင့်မောင်းထားခြင်းကြောင့်ဖြစ်ပြီး ခွဲထုတ်ရန်ကျန်သည်။
