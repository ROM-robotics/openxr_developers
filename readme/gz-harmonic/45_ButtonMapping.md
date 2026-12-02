# $\color{#00c853}{\text{Step 45 Quest Button Mapping}}$

Project: [openxr_ws/gz-harmonic/gazebo_openxr_step45_Button_Mapping](../../openxr_ws/gz-harmonic/gazebo_openxr_step45_Button_Mapping)။
Step 44 ([44_VRDashboard.md](./44_VRDashboard.md)) ကို ကူးယူပြီး ဆက်လုပ်ထားသည်။ Step 44 မူရင်းကို မပြင်ပါ။

## $\color{red}{\text{ခလုတ်များ}}$

| ခလုတ် | လုပ်ဆောင်ချက် | ရှင်းလင်းချက် |
|---|---|---|
| Right Trigger | Select | ray ညွှန်ရာ object ကို ရွေး (အစိမ်းရောင် wireframe) |
| Left Trigger | Sprint | ဖိထားစဉ် လျှောက်ခြင်း 2.5 ဆမြန် |
| Left / Right Grip | Grab | ray ညွှန်ရာ object ကို ကိုင်ပြီး လက်နှင့်အတူရွှေ့ |
| A | Pause | Simulation ကို pause နှင့် play ပြောင်း |
| B | Recenter | လက်ရှိ ခေါင်းလှည့်ရာဘက်ကို ရှေ့ဟုသတ်မှတ် |
| X | CycleDashboard | Dashboard ကို Wrist၊ HUD၊ Off ပြောင်း |
| Y | ResetWorld | Model အားလုံးကို မူလနေရာသို့ပြန်ထား |
| Left Thumbstick | လျှောက် | ခလုတ်ပြောင်းလို့မရ (analog) |
| Right Thumbstick | လှည့် | ခလုတ်ပြောင်းလို့မရ (analog) |

Step 43/44 ၏ right stick click (pause) နှင့် left stick click (dashboard) ကို ဖယ်ထားပြီး A နှင့် X သို့ရွှေ့ထားသည်။ Left trigger ဖြင့် select မလုပ်တော့ပါ။ ယခု Select သည် right trigger တစ်ခုတည်း။ ခလုတ်များကို ပြောင်းလိုလျှင် အောက်ပါအတိုင်း။ Y (ResetWorld) သည် world တစ်ခုလုံးကို ပြန်ထားသဖြင့် မတော်တဆနှိပ်မိပါက ဆွဲထားသော object များလည်း မူလနေရာပြန်သွားမည်။

## $\color{red}{\text{ခလုတ်ပြောင်းနည်း}}$

[config/controls.conf](../../openxr_ws/gz-harmonic/gazebo_openxr_step45_Button_Mapping/config/controls.conf) ကိုပြင်ပြီး Gazebo ကို ပြန်စ (`gg`)။ Build ပြန်မလိုပါ။

```text
# Action = Button [, Button ...]      Action = None  ဖြင့် ပိတ်
Pause = LeftStick
Grab = RightGrip
Sprint = None
```

- Action: `Select`၊ `Grab`၊ `Sprint`၊ `Pause`၊ `Recenter`၊ `ResetWorld`၊ `CycleDashboard`။
- Button: `LeftTrigger`၊ `RightTrigger`၊ `LeftGrip`၊ `RightGrip`၊ `X`၊ `Y`၊ `A`၊ `B`၊ `LeftStick`၊ `RightStick`။
- ဖိုင်ထဲတွင် မဖော်ပြသော action သည် default ကိုသုံးသည်။ နာမည်မှားလျှင် ထိုလိုင်းကိုကျော်ပြီး `[XRControls]` error log ထုတ်သည်။ စတင်ချိန်တွင် ခလုတ်အားလုံးကို log ထုတ်ပြသည်။
- `gg` သည် လက်ရှိ project ၏ `config/controls.conf` ကို `GZ_OPENXR_CONTROLS` ဖြင့်ပေးသည်။ ဖိုင်အစားအခြားနေရာ သုံးလိုလျှင် `GZ_OPENXR_CONTROLS=/path/controls.conf gg`။ ဖိုင်မရှိလျှင် `$XDG_CONFIG_HOME/gazebo_openxr/controls.conf`၊ ထိုမှမရှိလျှင် code ထဲက default။

## $\color{red}{\text{Code ဖွဲ့စည်းပုံ}}$

ခလုတ်ကို ဘာလုပ်မလဲ ဆုံးဖြတ်ချက်အားလုံးသည် [XRControls](../../openxr_ws/gz-harmonic/gazebo_openxr_step45_Button_Mapping/include/XRControls.hh) တစ်နေရာတည်းတွင်ရှိသည်။

- `XRInput` — X၊ Y၊ A၊ B (boolean) ကို ဖတ်ပြီး `HandState::primary` (ဘယ်လက် X၊ ညာလက် A) နှင့် `secondary` (Y၊ B) ဟုပေးသည်။ Oculus Touch နှင့် Meta Touch Plus binding နှစ်ခုလုံးပါသည်။
- `XRControls` — `Button`၊ `Action` enum နှစ်ခုနှင့် binding table (`DefaultBindings()`)။ `Update()` သည် ယခုနှိပ်လိုက်သော ခလုတ်များ (hysteresis 0.6/0.3) ကိုပြန်ပေးပြီး `Value()`၊ `Remap()` က held action များ (Select၊ Grab၊ Sprint) ၏ တန်ဖိုးပေးသည်။
- `GazeboOpenXR::UpdateControls()` — frame တိုင်း `switch` တစ်ခုတည်းဖြင့် action တစ်ခုချင်းစီ ဘာလုပ်သည်ကို ခေါ်သည် (`TogglePause`၊ `RequestRecenter`၊ `ResetWorld`၊ `CycleDashboard`)။ ခလုတ်နှိပ်လျှင် ထိုလက်ကို တုန်စေသည်။
- Action အသစ်ထည့်လိုလျှင်: `Action` enum၊ `kActionNames`၊ `DefaultBindings()` နှင့် `UpdateControls()` ၏ `switch` တွင် တစ်ကြောင်းစီထည့်ရန်။
- `XRWorldBridge::ResetWorld()` — `/world/<name>/control` သို့ `reset { all: true }` ပို့သည်။

## $\color{red}{\text{Gazebo GUI နှင့် gg}}$

- [config/gui.config](../../openxr_ws/gz-harmonic/gazebo_openxr_step45_Button_Mapping/config/gui.config) မှ **World** (component inspector) နှင့် **Entity tree** panel နှစ်ခုကို ဖယ်ထားပြီး **Gazebo OpenXR** panel ကို ညာဘက်တွင် docked အဖြစ် အလိုအလျောက်ပြသည်။ ပြန်လိုလျှင် Gazebo ၏ default config (`/usr/share/gz/gz-sim8/gui/gui.config`) မှ `ComponentInspector` နှင့် `EntityTree` plugin block ကို ပြန်ကူးထည့်ပါ။
- `~/.bash_vr` တွင် `gg` သည် အရင် `--gui-config` မပါသော alias ဟောင်းဖြစ်နေသဖြင့် plugin auto မပေါ်ခြင်းဖြစ်သည်။ ယခု repo ရှိ `openxr_ws/bash/` ဖိုင်များနှင့် တူအောင် `gg()` function ဖြင့် အစားထိုးပြီး WiVRn dashboard မပွင့်သေးလျှင် အရင်ဖွင့်ပေးသည်။ ပြင်ပြီးနောက် terminal အသစ်ဖွင့်သည် သို့မဟုတ် `source ~/.bash_vr` ပြန်လုပ်ပါ။ (ဖွင့်ထားသော terminal တွင် alias ဟောင်း ကျန်နေနိုင်သဖြင့် `gg` ကို `type gg` ဖြင့် စစ်ပါ။)

## $\color{red}{\text{Run နည်း}}$

```bash
# build
cd /home/mr_robot/Desktop/Git/openxr_developers/openxr_ws/gz-harmonic/gazebo_openxr_step45_Button_Mapping
. "../../bash/. bash_vr_example"
bbvr
```

```bash
# GUI
gg
```

```bash
# CLI
gg 2>&1 | grep --line-buffered -E '^\[XRControls\]|^\[XRSim\]|^\[XRDashboard\]'
```

```bash
ctest --test-dir build --output-on-failure
```

## $\color{red}{\text{စမ်းသပ်မှု}}$

- `XRControlsTest` — default mapping (A/B/X/Y ကို မှန်သောလက်နှင့် ဖမ်း)၊ ဖိထားခြင်းက မထပ်ခြင်း၊ trigger နှစ်ဖက်ခွဲခြင်း (Select က right၊ Sprint က left)၊ grip နှစ်ဖက်၊ ဖိုင်ဖြင့် Pause ပြောင်းခြင်း၊ `None` ဖြင့် ပိတ်ခြင်း၊ မဖော်ပြသော action က default ကျန်ခြင်း၊ မှားသောလိုင်းကိုကျော်ခြင်း၊ ပို့ပေးသော `controls.conf` က default နှင့်တူခြင်း။
- ctest 15 ခုလုံး pass ဖြစ်သည်။

## $\color{red}{\text{Live စမ်းသပ်မှု}}$

- `gg` နည်းအတိုင်း Gazebo ကိုဖွင့်ရာ `controls.conf` ကို load လုပ်ပြီး ခလုတ်ရှစ်ခုကို `[XRControls] ... = ...` ဟု log ထုတ်ကြောင်း အတည်ပြုသည်။
- Quest ထဲတွင် ခလုတ်များကို မစမ်းရသေးပါ (စမ်းချိန်တွင် headset tracking မရသေးပါ)။ A၊ B၊ X၊ Y နှင့် Left Trigger ၏ လုပ်ဆောင်ချက်များကို user ထံမှ အတည်ပြုရန်ကျန်သည်။
