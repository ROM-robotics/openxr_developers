# $\color{#00c853}{\text{Step 43 Thumbstick Haptics Simulation Commands}}$

Project: [openxr_ws/gz-harmonic/gazebo_openxr_step43_Thumbstick_Haptics](../../openxr_ws/gz-harmonic/gazebo_openxr_step43_Thumbstick_Haptics)။
Step 42 ([42_GrabMoveRelease.md](./42_GrabMoveRelease.md)) ကို ကူးယူပြီး ဆက်လုပ်ထားသည်။ Step 42 မူရင်းကို မပြင်ပါ။

## $\color{red}{\text{ရည်ရွယ်ချက်}}$

Thumbstick ဖြင့် VR ထဲတွင် လျှောက်ခြင်း၊ လှည့်ခြင်း၊ simulation ကို pause/play လုပ်ခြင်းနှင့် controller တုန်ခြင်း (haptics) ဖြင့် feedback ပေးခြင်း။ World တွင် robot မရှိသေးသောကြောင့် robot command ကို ဤအဆင့်တွင် မထည့်ပါ။ Pause/play သည် simulation command ၏ ပထမဆုံး နမူနာဖြစ်သည်။

## $\color{red}{\text{ထိန်းချုပ်ပုံ}}$

| ထည့်သွင်းမှု | လုပ်ဆောင်ချက် |
|---|---|
| ဘယ်လက် thumbstick | ခေါင်းကြည့်ရာဘက်ကို ရှေ့၊ နောက်၊ ဘေး ရွှေ့ (2 m/s) |
| ညာလက် thumbstick ဘယ်၊ ညာ | ခေါင်းတည်နေရာတွင် လှည့် (90 degree/s) |
| ညာလက် thumbstick ကို ဖိနှိပ် | Simulation pause နှင့် play ကို ပြောင်း |
| Hover | အလွန်ပျော့သော တုန်ခါမှု (0.15) |
| Trigger ဖြင့် select | 0.5၊ select ပြန်ရှင်းလျှင် 0.25 |
| Grip ဖြင့် grab | 0.9၊ release လုပ်လျှင် 0.3 |

## $\color{red}{\text{ထပ်တိုးထားသည်များ}}$

```mermaid
flowchart TD
    Input["XRInput - thumbstick click haptic"]
    Loco["XRLocomotion - anchor ရွှေ့ခြင်း"]
    Camera["XRCamera - worldAnchor"]
    Manager["XRInteractionManager - haptic cue"]
    Bridge["XRWorldBridge - pause play"]
    Server["Gazebo server control stats"]
    Input --> Camera
    Camera --> Loco --> Camera
    Camera --> Bridge --> Server
    Manager --> Input
    classDef cls fill:#1e66f5,color:#ffffff
    classDef fn fill:#a6e3a1,color:#000000
    classDef st fill:#9ca3af,color:#000000
    class Input,Camera,Manager,Bridge cls
    class Loco fn
    class Server st
```

- [XRInput.cc](../../openxr_ws/gz-harmonic/gazebo_openxr_step43_Thumbstick_Haptics/src/XRInput.cc) — `/input/thumbstick` (vector2f)၊ `/input/thumbstick/click` (boolean)၊ `/output/haptic` (vibration) ကို Oculus Touch နှင့် Meta Touch Plus binding နှစ်ခုလုံးတွင်ထည့်သည်။ `Vibrate(hand, amplitude, seconds)` ဖြင့် `xrApplyHapticFeedback` ကိုခေါ်သည်။
- [XRLocomotion.hh](../../openxr_ws/gz-harmonic/gazebo_openxr_step43_Thumbstick_Haptics/include/XRLocomotion.hh) — Stick ကို deadzone 0.15 ဖြင့် ပြောင်းပြီး Gazebo world anchor ကို ရွှေ့သည်။ Anchor သည် tracking space ကို world ထဲသို့ထားသော transform ဖြစ်သောကြောင့် မျက်လုံး၊ controller နှင့် grab လုပ်ထားသော object အားလုံး အတူလိုက်သည်။ လှည့်ခြင်းသည် ခေါင်း၏ world position အနီးတွင် ဖြစ်သောကြောင့် anchor ကို ဗဟိုပြု၍ လှည့်ခြင်းမဖြစ်ပါ။ Frame ကြားကွာဟမှု 0.1 s ထက်ကြီးလျှင် 0.1 s သို့ကန့်သတ်ပြီး ရုတ်တရက်ခုန်ကူးမှုမဖြစ်စေရန်လုပ်သည်။
- [XRCamera.cc](../../openxr_ws/gz-harmonic/gazebo_openxr_step43_Thumbstick_Haptics/src/XRCamera.cc) — Eye pose မတွက်မီ `ApplyLocomotion()` ကိုခေါ်သည်။ ညာ stick click ကို press တစ်ကြိမ်လျှင် တစ်ကြိမ်သာ pause toggle ခေါ်သည်။ Session ရပ်သည့်အခါ anchor ကို မူလ `(0, 0, 2)` သို့ပြန်ထားသည်။
- [XRWorldBridge.hh](../../openxr_ws/gz-harmonic/gazebo_openxr_step43_Thumbstick_Haptics/include/XRWorldBridge.hh) — `/world/<name>/stats` ကို subscribe လုပ်ပြီး paused ဖြစ်မဖြစ်သိကာ `/world/<name>/control` ကို `pause` ဖြင့်ခေါ်သည်။ Stats မရသေးလျှင် ဘာမှမလုပ်ပါ။
- [XRInteractionManager.hh](../../openxr_ws/gz-harmonic/gazebo_openxr_step43_Thumbstick_Haptics/include/XRInteractionManager.hh) — Hover၊ select၊ grab၊ release တို့တွင် haptic sink ကိုခေါ်သည်။

## $\color{red}{\text{Run နည်း}}$

```bash
# build
cd /home/mr_robot/Desktop/Git/openxr_developers/openxr_ws/gz-harmonic/gazebo_openxr_step43_Thumbstick_Haptics
. "../../bash/. bash_vr_example"
bbvr
```

```bash
# GUI - WiVRn ကို Wi-Fi ဖြင့်ချိတ်ပြီး Gazebo ဖွင့်
gg
```

Log ကိုကြည့်လိုလျှင်:

```bash
# CLI
gg 2>&1 | grep --line-buffered -E '^\[XRMove\]|^\[XRSim\]|^\[XRInput\] haptic|^\[XRGrab\]|^\[XRSelect\]'
```

`actor.sdf` world သည် စတင်ချိန်တွင် paused ဖြစ်နေသည်။ ညာ stick ကို ဖိနှိပ်လျှင် play ဖြစ်ပြီး box သည် physics အတိုင်းကျသည်။

## $\color{red}{\text{စမ်းသပ်မှု}}$

```bash
ctest --test-dir build --output-on-failure
```

- `XRLocomotionTest` — deadzone၊ ရှေ့/ဘေး ရွှေ့ပုံ (yaw 0 နှင့် 90 degree)၊ frame gap ကန့်သတ်ခြင်း၊ ခေါင်းတည်နေရာကို မရွှေ့ဘဲ လှည့်ခြင်း။
- `XRWorldBridgeTest` — stats မှ paused ကိုသိပြီး ဆန့်ကျင်ဘက် `pause` ကို control service သို့ပို့ကြောင်း (pause ပြီး play)။
- `XRInteractionManagerTest` — hover 0.15၊ select 0.5၊ grab 0.9၊ release 0.3 တို့ကို haptic sink သို့ပို့ကြောင်း။
- `XRRuntimeSwapchainTest` ၏ fake runtime တွင် `xrGetActionStateVector2f`, `xrGetActionStateBoolean`, `xrApplyHapticFeedback` ထည့်ထားသည်။
- ctest 12 ခုလုံး pass ဖြစ်သည်။

## $\color{red}{\text{Quest live စမ်းသပ်မှု}}$

- Sim သည် paused ဖြစ်နေရာမှ ညာ stick ကိုနှိပ်လျှင် `[XRSim] play requested` ပေါ်ပြီး box သည် physics အတိုင်းလှုပ်သည်။
- ဘယ်လက် stick ဖြင့် anchor သည် `(0, 0, 2)` မှ `x≈2.1` သို့ရွှေ့ပြီး ညာ stick ဖြင့် yaw ပြောင်းသည်ကို `[XRMove]` log တွင်တွေ့သည်။ User လည်း ရွှေ့/လှည့်ရကြောင်း အတည်ပြုသည်။
- `[XRInput] haptic ...` log (hover 0.15၊ grab 0.9၊ release 0.3) ပေါ်ပြီး user က controller တုန်ကြောင်း အတည်ပြုသည်။

## $\color{red}{\text{ကန့်သတ်ချက်}}$

- Locomotion သည် အလျားလိုက်သာ ရွှေ့ပြီး z (အမြင့်) ကို မပြောင်းပါ။ မြေပြင်နှင့် collision မစစ်ပါ။
- Snap turn၊ comfort vignette မပါ။ Smooth locomotion ကြောင့် motion sickness ဖြစ်နိုင်သည်။
- Robot command (cmd_vel) မထည့်ရသေးပါ။ World တွင် robot ထည့်ပြီးမှ ညာ/ဘယ် stick ကို mapping ပြောင်းရန်လို သည်။
- Frame rate 60 Hz ဝန်းကျင်ကြောင့် locomotion မျက်စိထဲတွင် ပြတ်သလိုခံစားရနိုင်သည်။
