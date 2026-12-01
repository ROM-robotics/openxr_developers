# $\color{#00c853}{\text{Step 41 Object Selection}}$

Project: [openxr_ws/gz-harmonic/gazebo_openxr_step41_Object_Selection](../../openxr_ws/gz-harmonic/gazebo_openxr_step41_Object_Selection)။
Step 40 ([40_ControllerVisualization.md](./40_ControllerVisualization.md)) ကို ကူးယူပြီး ဆက်လုပ်ထားသည်။ Step 40 မူရင်းကို မပြင်ပါ။

## $\color{red}{\text{ရည်ရွယ်ချက်}}$

Controller ၏ aim ray ကို Gazebo scene ထဲသို့ ပစ်ပြီး ထိသော object ကို hover လုပ်ကာ trigger နှိပ်လျှင် select လုပ်သည်။ Object ကို ရွှေ့ခြင်း (grab, move) သည် Step 42 ဖြစ်သည်။

## $\color{red}{\text{ထပ်တိုးထားသည်များ}}$

```mermaid
flowchart TD
    Mapper["XRControllerMapper - aim pose"]
    Manager["XRInteractionManager - ray query"]
    Logic["XRSelectionLogic - trigger press"]
    Renderer["XRControllerRenderer - ray length"]
    Scene["Gazebo OGRE2 scene - wireframe highlight"]
    Mapper --> Manager
    Manager --> Logic
    Manager --> Scene
    Manager --> Renderer
    classDef cls fill:#1e66f5,color:#ffffff
    classDef fn fill:#a6e3a1,color:#000000
    classDef st fill:#9ca3af,color:#000000
    class Manager,Renderer cls
    class Logic fn
    class Mapper,Scene st
```

- [XRInteractionManager.hh](../../openxr_ws/gz-harmonic/gazebo_openxr_step41_Object_Selection/include/XRInteractionManager.hh) — hand တစ်ဖက်ချင်းစီ၏ aim ray ကို `gz::rendering::RayQuery` ဖြင့် ပစ်သည်။ ထိသော visual ၏ parent ကို root ၏ child (model visual) အထိတက်ပြီး ၎င်း၏ အမည်ကို hover object အဖြစ်ယူသည်။ `ground_plane` နှင့် `xr_` ဖြင့်စသော controller visual များကို မထည့်ပါ။
- [XRSelectionLogic.hh](../../openxr_ws/gz-harmonic/gazebo_openxr_step41_Object_Selection/include/XRSelectionLogic.hh) — trigger 0.6 နှင့်အထက်တွင် နှိပ်သည်၊ 0.3 နှင့်အောက်တွင် လွှတ်သည်။ Hover ရှိသော object ကိုနှိပ်လျှင် select၊ select လုပ်ပြီးသား object ကို ထပ်နှိပ်လျှင် deselect၊ အလွတ်နေရာကိုနှိပ်လျှင် selection ရှင်းသည်။
- Hover object ကို အဝါရောင် wireframe box၊ selected object ကို အစိမ်းရောင် wireframe box ဖြင့်ပြသည်။ Selection သည် ray ကို ဘေးရွှေ့လည်း မပျောက်ပါ။
- Ray သည် object နှင့်ထိသည့်နေရာတွင် တိုသွားပြီး မထိလျှင် 2 m အသေဖြစ်သည်။
- Controller ကို tracking ပျောက်လျှင် hover ပျောက်သော်လည်း selection မပျောက်ပါ။
- Controller ၏ ကိုယ်ပိုင် ray က query ကို မပိတ်ဆို့စေရန် query မတိုင်မီ controller visual များကို ဝှက်ပြီး ပြန်ပြသည်။

## $\color{red}{\text{Run နည်း}}$

```bash
# build
cd /home/mr_robot/Desktop/Git/openxr_developers/openxr_ws/gz-harmonic/gazebo_openxr_step41_Object_Selection
. "../../bash/. bash_vr_example"
bbvr
```

```bash
# GUI - WiVRn ကို Wi-Fi ဖြင့်ချိတ်ပြီး Gazebo ဖွင့်
gg
```

Hover နှင့် select log ကိုကြည့်လိုလျှင်:

```bash
# CLI
gg 2>&1 | grep --line-buffered -E '^\[XRSelect\]'
```

## $\color{red}{\text{စမ်းသပ်မှု}}$

```bash
ctest --test-dir build --output-on-failure
```

- `XRSelectionLogicTest` — press edge၊ hysteresis၊ select၊ deselect၊ အခြား object သို့ပြောင်းခြင်း၊ အလွတ်နေရာနှိပ်ခြင်းတို့ကို စစ်သည်။
- `XRInteractionManagerTest` — OGRE2 scene ထဲတွင် model visual (nested link visual ပါ) ကို ray ဖြင့် 2.5 m တွင်ထိကြောင်း၊ empty space နှင့် `ground_plane` ကို မရွေးကြောင်း၊ trigger နှိပ်လျှင် select လုပ်ပြီး ray ဘေးရွှေ့လည်း selection ကျန်ကြောင်း၊ အလွတ်နေရာနှိပ်လျှင် ရှင်းကြောင်းကို စစ်သည်။
- ctest 9 ခုလုံး pass ဖြစ်သည်။

## $\color{red}{\text{Quest live စမ်းသပ်မှု}}$

- `box` ကို ညွှန်လျှင် ray တိုသွားပြီး (log တွင် 1.7 m ဝန်းကျင်) အဝါရောင် wireframe ပေါ်ကြောင်း၊ trigger နှိပ်လျှင် အစိမ်းရောင်ပြောင်းကြောင်း user က အတည်ပြုသည်။
- `[XRSelect] right selected: box` ကဲ့သို့ log ပေါ်သည်။
- Actor များ (skinned mesh) ကို hover လုပ်သည်ကို log တွင် မတွေ့ပါ။ ၎င်းတို့ကို ရွေးလိုလျှင် Step 42 မတိုင်မီ ထပ်စစ်ရန်လို သည်။

## $\color{red}{\text{ဆက်လုပ်ရန်}}$

- Step 42: grip button ထည့်ပြီး selected object ကို grab, move, release လုပ်ခြင်း။ Object အမည်သည် Gazebo entity အမည်နှင့်တူသောကြောင့် server ၏ `/world/<world_name>/set_pose` ကို ခေါ်နိုင်သည်။
