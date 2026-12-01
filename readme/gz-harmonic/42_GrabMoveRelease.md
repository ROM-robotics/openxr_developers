# $\color{#00c853}{\text{Step 42 Grab Move Release}}$

Project: [openxr_ws/gz-harmonic/gazebo_openxr_step42_Grab_Move](../../openxr_ws/gz-harmonic/gazebo_openxr_step42_Grab_Move)။
Step 41 ([41_ObjectSelection.md](./41_ObjectSelection.md)) ကို ကူးယူပြီး ဆက်လုပ်ထားသည်။ Step 41 မူရင်းကို မပြင်ပါ။

## $\color{red}{\text{ရည်ရွယ်ချက်}}$

Grip button ကိုနှိပ်ထားစဉ် controller ညွှန်နေသော (သို့မဟုတ် ရွေးထားသော) object ကို လက်နှင့်အတူ ရွှေ့ပြီး grip လွှတ်လျှင် Gazebo physics အတိုင်း ဆက်လုပ်စေသည်။ ဤအဆင့်သည် Direct Pose Control (`set_pose`) ဖြစ်ပြီး physics-based grab မဟုတ်ပါ။

## $\color{red}{\text{ထပ်တိုးထားသည်များ}}$

```mermaid
flowchart TD
    Input["XRInput - squeeze action"]
    Mapper["XRControllerMapper - grip pose"]
    Manager["XRInteractionManager - grab offset"]
    Logic["XRGrabLogic - press edge"]
    Bridge["XRWorldBridge - set_pose request"]
    Server["Gazebo server UserCommands"]
    Input --> Mapper --> Manager
    Manager --> Logic
    Manager --> Bridge --> Server
    classDef cls fill:#1e66f5,color:#ffffff
    classDef fn fill:#a6e3a1,color:#000000
    classDef st fill:#9ca3af,color:#000000
    class Manager,Bridge,Input cls
    class Logic,Mapper fn
    class Server st
```

- [XRInput.cc](../../openxr_ws/gz-harmonic/gazebo_openxr_step42_Grab_Move/src/XRInput.cc) — `/input/squeeze/value` float action ကို Oculus Touch နှင့် Meta Touch Plus binding နှစ်ခုလုံးတွင်ထည့်ပြီး `HandState::squeeze` ကိုပေးသည်။
- [XRGrabLogic.hh](../../openxr_ws/gz-harmonic/gazebo_openxr_step42_Grab_Move/include/XRGrabLogic.hh) — Grip 0.7 နှင့်အထက်တွင် နှိပ်၊ 0.3 နှင့်အောက်တွင် လွှတ်သည်။ အသစ်နှိပ်သည့် အချိန်တွင်သာ grab လုပ်သည် (grip ကိုကိုင်ထားပြီး object ပေါ်ရွှေ့ဝင်လျှင် မဆွဲပါ)။ Controller tracking ပျောက်လျှင် grab ကိုရပ်ပြီး object ကို မရွှေ့တော့ပါ။
- [XRInteractionManager.hh](../../openxr_ws/gz-harmonic/gazebo_openxr_step42_Grab_Move/include/XRInteractionManager.hh) — Grab စချိန်တွင် `grip.Inverse() * objectWorldPose` ကို သိမ်းပြီး တစ်ဖရိမ်စီ `grip * offset` ကို pose sink သို့ပို့သည်။ ထို့ကြောင့် object သည် လက်နှင့်အတူ position နှင့် orientation နှစ်မျိုးလုံး လိုက်သည်။ Grab target သည် hover ဖြစ်နေသော object၊ မရှိလျှင် ရွေးထားသော object ဖြစ်သည်။
- [XRWorldBridge.hh](../../openxr_ws/gz-harmonic/gazebo_openxr_step42_Grab_Move/include/XRWorldBridge.hh) — `gz::transport` ဖြင့် `/world/<name>/set_pose` (`gz.msgs.Pose` မှ `gz.msgs.Boolean`) ကိုခေါ်သည်။ World အမည်ကို service စာရင်းမှ ရှာသည်။ Request သုံးခုထက်ပိုပြီး မပြီးသေးလျှင် ဟောင်းသော pose များမစုပုံစေရန် ကျော်သည်။ World တွင် `UserCommands` system ရှိရမည်။
- Grab လုပ်နေသော object ကို အစိမ်းရောင် wireframe ဖြင့်ပြသည်။ Log: `[XRGrab] right grabbed: box`, `[XRGrab] right released: box`။

## $\color{red}{\text{Hover ပြတ်ပေါ်ကို ပြင်ခြင်း}}$

Step 41 တွင် hover သည် တစ်ဖရိမ်စီ ပြတ်ပေါ်နေခြင်း ("hover cleared" ထပ်ခါထပ်ခါ) ကို Step 42 live စမ်းစဉ် တွေ့ခဲ့သည်။ `GZ_OPENXR_SELECT_DEBUG=1` ဖြင့် ray hit ကို log ထုတ်ကြည့်ရာ aim ray သည် object ပတ်လည်ရှိ hover highlight box (`xr_select_right_hover`) ကိုပင် ပထမဆုံးထိနေသည်ကို တွေ့ရသည်။ ယခု ray သည် `xr_` ဖြင့်စသော ကိုယ်ပိုင် visual များကို ဖြတ်ကျော်ပြီး ဆက်ပစ်သည်။

## $\color{red}{\text{Run နည်း}}$

```bash
# build
cd /home/mr_robot/Desktop/Git/openxr_developers/openxr_ws/gz-harmonic/gazebo_openxr_step42_Grab_Move
. "../../bash/. bash_vr_example"
bbvr
```

```bash
# GUI - WiVRn ကို Wi-Fi ဖြင့်ချိတ်ပြီး Gazebo ဖွင့်
gg
```

Hover, select, grab log ကိုကြည့်လိုလျှင်:

```bash
# CLI
gg 2>&1 | grep --line-buffered -E '^\[XRSelect\]|^\[XRGrab\]'
```

Box ကို တိုက်ရိုက်ရွှေ့ပြီး `set_pose` service ကို စစ်လိုလျှင်:

```bash
gz service -s /world/actors/set_pose --reqtype gz.msgs.Pose --reptype gz.msgs.Boolean --timeout 3000 --req 'name: "box", position: {x: 3, y: 0, z: 1.5}'
```

## $\color{red}{\text{စမ်းသပ်မှု}}$

```bash
ctest --test-dir build --output-on-failure
```

- `XRGrabLogicTest` — fresh press၊ target မရှိလျှင် မဆွဲခြင်း၊ grip ကိုင်ပြီး object ပေါ်ရွှေ့ဝင်လျှင် မဆွဲခြင်း၊ tracking ပျောက်လျှင် ရပ်ခြင်း၊ release ပြီးမှ ပြန်ဆွဲနိုင်ခြင်း။
- `XRWorldBridgeTest` — gz-transport service ဖြင့် world အမည်ကိုရှာပြီး model အမည်၊ position နှင့် orientation မှန်မှန်ပို့ကြောင်း။
- `XRInteractionManagerTest` — Grab စချိန် pose နှင့် လက် 1 m ရွှေ့ပြီးနောက် pose (`(0, 1, 0)`)၊ release ပြီးနောက် sink ကို မခေါ်ကြောင်း။
- ctest 11 ခုလုံး pass ဖြစ်သည်။

## $\color{red}{\text{Live စမ်းသပ်မှု}}$

- `gz service` ဖြင့် `set_pose` ကိုတိုက်ရိုက်ခေါ်ရာ server ရှိ `box` ပြောင်းလဲကြောင်း `dynamic_pose/info` တွင်အတည်ပြုသည်။
- Quest ပေါ်တွင် `[XRGrab] right grabbed: box` နှင့် `released` သုံးကြိမ်ပေါ်ပြီး `/world/actors/set_pose` bridge ကိုသုံးကာ server ရှိ box ၏ pose (`x≈2.92, y≈0.23`) ပြောင်းလဲကြောင်း တွေ့ရသည်။
- Grab ခံစားရပုံ (လက်နှင့်အတူ ချောမွေ့စွာလိုက်ခြင်း၊ latency) ကို user ထံမှ မျက်စိဖြင့် အတည်ပြုရန်ကျန်သည်။

## $\color{red}{\text{ကန့်သတ်ချက်}}$

- Direct pose control ဖြစ်သောကြောင့် grab နေစဉ် physics နှင့် ပွတ်တိုက်နိုင်သည် (gravity က ဆွဲသော်လည်း တစ်ဖရိမ်စီ `set_pose` က ပြန်ထားသည်)။ Release လုပ်သောအခါ velocity ကို မသုညပြုပါ။ Physics-based grab (joint သို့မဟုတ် force) သည် နောက်အဆင့်ဖြစ်သည်။
- Object ၏ pose ကို GUI scene မှ ဖတ်သော်လည်း server မှ ပြန်လာသော pose သည် latency ရှိသည်။
- Actor (skinned mesh) များကို ray ဖြင့်မထိသေးပါ။
