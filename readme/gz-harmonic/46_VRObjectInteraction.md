# $\color{#00c853}{\text{Step 46 VR Object Interaction}}$

Project: [openxr_ws/gz-harmonic/gazebo_openxr_step46_VR_Interaction](../../openxr_ws/gz-harmonic/gazebo_openxr_step46_VR_Interaction)။
Step 45 ([45_ButtonMapping.md](./45_ButtonMapping.md)) ကို ကူးယူပြီး ဆက်လုပ်ထားသည်။ Step 45 မူရင်းကို မပြင်ပါ။
ခလုတ် mapping၊ `controls.conf`၊ XRControls၊ XRInput၊ `UpdateControls()`၊ dashboard၊ locomotion မပြောင်းပါ။

## $\color{red}{\text{သုံးပုံ}}$

1. Controller ဖြင့် object ကိုညွှန် (အဝါရောင် wireframe = hover)။
2. **Right Trigger** နှိပ် — ရွေး (အစိမ်းရောင် wireframe)။
3. **Grip** (ဘယ် သို့မဟုတ် ညာ) ကိုဖိထား — ကိုင် (cyan wireframe)။ Object သည် လက်နှင့်အတူ position နှင့် rotation လိုက်သည်။
4. Grip လွှတ် — Gazebo physics ပြန်အလုပ်လုပ်သည်။ လက်ရွှေ့နေစဉ်လွှတ်လျှင် လက်ဦးနှုန်းဖြင့် ပစ်ထွက်သည်။

ယခင် Step 45 နှင့်ကွာခြားချက်: Grab ကို **ရွေးထားသော object** ကိုသာ လုပ်နိုင်သည် (hover ဖြစ်နေရုံနှင့် မရတော့ပါ)။ Selection ကို လက်နှစ်ဖက်မျှဝေသည်။ ကိုင်ထားစဉ် trigger ဖြင့် selection မပြောင်းနိုင်ပါ။

## $\color{red}{\text{Architecture}}$

```mermaid
flowchart TD
    Input["XRInput + XRControls"]
    Update["GazeboOpenXR UpdateControls"]
    Manager["XRInteractionManager"]
    Raycast["XRRaycast"]
    Selection["XRSelectionLogic"]
    GrabLogic["XRGrabLogic"]
    ObjGrab["XRObjectGrab"]
    Transform["XRObjectTransform"]
    State["XRInteractionState"]
    Bridge["XRWorldBridge"]
    Plugin["VRGrabSystem server plugin"]
    World["Gazebo Harmonic world"]
    Input --> Update --> Manager
    Manager --> Raycast
    Manager --> Selection
    Manager --> GrabLogic
    Manager --> ObjGrab --> Transform
    Manager --> State
    Manager --> Bridge
    Bridge -->|"/xr/grab/hold and release"| Plugin --> World
    Bridge -->|"set_pose fallback"| World
    Plugin -->|"/xr/grab/eligible"| Bridge
    classDef cls fill:#1e66f5,color:#ffffff
    classDef fn fill:#a6e3a1,color:#000000
    classDef st fill:#9ca3af,color:#000000
    class Manager,Bridge,Plugin cls
    class Raycast,Selection,GrabLogic,ObjGrab,Transform,State fn
    class Input,Update,World st
```

| Class | တာဝန် |
|---|---|
| [XRRaycast](../../openxr_ws/gz-harmonic/gazebo_openxr_step46_VR_Interaction/include/XRRaycast.hh) | Aim ray မှ model visual ကိုရှာ။ `xr_` ကိုယ်ပိုင် visual များကိုဖြတ်၊ ground ဖြင့်ရပ်၊ max distance ကျော်လျှင် hit မရှိ |
| [XRSelectionLogic](../../openxr_ws/gz-harmonic/gazebo_openxr_step46_VR_Interaction/include/XRSelectionLogic.hh) | Trigger 0.6/0.3 hysteresis။ Hover ပေါ်နှိပ်လျှင်ရွေး၊ ထပ်နှိပ်လျှင်ဖြုတ်၊ နေရာလွတ်ပေါ်နှိပ်လျှင် clear |
| [XRGrabLogic](../../openxr_ws/gz-harmonic/gazebo_openxr_step46_VR_Interaction/include/XRGrabLogic.hh) | Grip 0.7/0.3၊ အသစ်နှိပ်မှသာ grab၊ tracking ပျောက်လျှင်ရပ်။ `Cancel()` ထပ်တိုး |
| [XRObjectGrab](../../openxr_ws/gz-harmonic/gazebo_openxr_step46_VR_Interaction/include/XRObjectGrab.hh) | ဘယ်လက်က ဘယ် model ကိုင်သည်၊ grab offset။ Model တစ်ခုကို လက်တစ်ဖက်သာ ကိုင်နိုင် |
| [XRObjectTransform](../../openxr_ws/gz-harmonic/gazebo_openxr_step46_VR_Interaction/include/XRObjectTransform.hh) | `Offset = grip⁻¹ · object`၊ `Apply = grip · offset`။ Grab ချိန်တွင် ခုန်မထွက် |
| [XRInteractionState](../../openxr_ws/gz-harmonic/gazebo_openxr_step46_VR_Interaction/include/XRInteractionState.hh) | Idle၊ Hovering၊ Selected၊ Grabbed၊ Manipulating၊ Releasing |
| [XRInteractionManager](../../openxr_ws/gz-harmonic/gazebo_openxr_step46_VR_Interaction/include/XRInteractionManager.hh) | အပေါ်ပါအားလုံးကိုချိတ်၊ highlight ဆွဲ၊ haptic cue၊ sink များခေါ် |
| [XRWorldBridge](../../openxr_ws/gz-harmonic/gazebo_openxr_step46_VR_Interaction/include/XRWorldBridge.hh) | `HoldObject`၊ `ReleaseObject`၊ `IsEligible`၊ `PluginPresent`။ Plugin မရှိလျှင် `set_pose` သို့ပြန်သွား |
| [VRGrabSystem](../../openxr_ws/gz-harmonic/gazebo_openxr_step46_VR_Interaction/include/VRGrabSystem.hh) | Server-side plugin (အောက်တွင်) |

State သည် frame တိုင်း အချက်လေးခု (hovering၊ selected၊ grabbed၊ moved) မှ တွက်သည်။ `Grabbed` = ကိုင်ပြီး လက်မရွှေ့သေး၊ `Manipulating` = လက် 2 cm ထက် (သို့ 3° ထက်) ရွှေ့ပြီး၊ `Releasing` = လွှတ်ပြီး 0.15 s။ ပြောင်းတိုင်း `[XRState] A -> B` log ထုတ်သည်။

## $\color{red}{\text{Physics ချဉ်းကပ်ပုံ}}$

Step 45 သည် frame တိုင်း `set_pose` ပို့သည်။ Gazebo (DART) သည် model ၏ velocity ကို မဖျက်သဖြင့် ကိုင်ထားစဉ် gravity velocity စုပုံပြီး လွှတ်လျှင် ရုတ်တရက်ကျသည်၊ လက်ဦးနှုန်းလည်း မပေးနိုင်ပါ။ ထို့ကြောင့် စစ်ဆေးထားသော gz-sim 8.15 API များဖြင့် ရွေးချယ်သည်။

| နည်း | ရလဒ် |
|---|---|
| Joint / constraint | Runtime တွင် joint ထည့်ဖယ်ရန် ခက်၊ controller ဘက်ဆွဲလျှင် physics နှင့်ပွတ်သတ်သည် |
| `set_pose` တစ်ခုတည်း | Velocity မရှင်း၊ gravity စုပုံ၊ release velocity မရ |
| **Temporary kinematic hold** (ရွေးသည်) | ကိုင်စဉ် pose ကို `Model::SetWorldPoseCmd` ဖြင့်သတ်မှတ်ပြီး link velocity ကို frame တိုင်း 0 ပြန်ထား။ လွှတ်လျှင် velocity command ပေးပြီး ဖယ်ရှား |

[VRGrabSystem](../../openxr_ws/gz-harmonic/gazebo_openxr_step46_VR_Interaction/src/VRGrabSystem.cc) သည် world ၏ system plugin (`<plugin filename="VRGrab" name="xr::VRGrabSystem"/>`)။

- `/xr/grab/hold` (`gz.msgs.Pose`: model အမည် + လိုချင်သော world pose) ကိုလက်ခံ၊ ကိုင်စဉ် model ကို ထိုနေရာတွင်ထား၊ link linear/angular velocity ကို 0 ထား။ Gravity ကြောင့် မဆင်း၊ collision ကျန်သည် (model ကို static မလုပ်ပါ)။
- `/xr/grab/release` (`gz.msgs.StringMsg`) လက်ခံလျှင် လက်ဦးနှုန်း (pose ကွာခြားချက်ကို smoothing လုပ်၊ အများဆုံး 4 m/s) ကို linear velocity ပေးပြီး physics ပြန်လွှတ်။ Velocity command သည် တစ် step ကျော်လျှင် ဖယ်ရှားသည် (မဖယ်လျှင် gravity ကို ဆက်ပယ်ဖျက်နေမည်)။
- Hold message 0.3 s မလာတော့လျှင် (tracking ပျောက်၊ Gazebo/VR ပိတ်) **velocity 0 ဖြင့်** အလိုအလျောက်လွှတ် — object အလိုလိုမပျံ။
- `/xr/grab/eligible` (`gz.msgs.StringMsg_V`) ကို 1 Hz ဖြင့်ထုတ် — **static မဟုတ်ပြီး collision ပါသော link ရှိသည့် model** သာ။ Client သည် ထိုစာရင်းအပြင် model (ground၊ ကာရံ၊ wall) ကို ရွေး/ကိုင်မရအောင် စစ်သည်။ ray သည် ၎င်းတို့ပေါ်ရပ်သည်။
- Plugin မရှိသော world (ဥပမာ `actor.sdf`) တွင် client သည် `set_pose` ကိုသာသုံးသည် (Step 45 အတိုင်း၊ လွှတ်ရင် physics နှင့်ဆက်ကျ၊ လက်ဦးနှုန်းမပေး)။

## $\color{red}{\text{Highlight}}$

gz-rendering ၏ `Visual::SetWireframe(true)` ကို object ကိုယ်တိုင်တွင်သုံးလျှင် object ပုံစံကို solid မှ wireframe သို့ ပြောင်းစေပြီး မူရင်း rendering state ကို ထိမိသည်။ ထို့ကြောင့် object ၏ bounding box ပတ်လည်တွင် **သီးသန့် overlay wireframe box** ဆွဲသည် (object ၏ material ကို လုံးဝမထိ)။

| အရောင် | အဓိပ္ပာယ် |
|---|---|
| အဝါ | Hover (ray ညွှန်ထား) |
| အစိမ်း | ရွေးထား |
| Cyan | ကိုင်ထား |

Box သည် axis-aligned bounding box ဖြစ်သဖြင့် စောင်းနေသော/ရှည်သော object (plank) တွင် အကွက်ပိုကြီးမည်။ အမှန်တကယ် mesh outline မဟုတ်ပါ။ Selection ပျက်ပြီး (model ပျောက်) အလိုအလျောက် clear။

## $\color{red}{\text{Tracking ပျောက်ခြင်း}}$

Controller tracking ပျောက်လျှင် grab ပြီးဆုံး၊ hold message ရပ်၊ release message မပို့ — server ၏ 0.3 s timeout က object ကို velocity 0 ဖြင့်လွှတ်သည်။ Object သည် မမျှော်လင့်ဘဲ မရွှေ့ပါ။

## $\color{red}{\text{Test world}}$

[worlds/vr_interaction.sdf](../../openxr_ws/gz-harmonic/gazebo_openxr_step46_VR_Interaction/worlds/vr_interaction.sdf) (world အမည် `vr_interaction`)။ `actor.sdf` သည် ကိုင်စရာ dynamic object မရှိသဖြင့် မသင့်တော်ပါ။

- Head သည် (0, 0, 2) တွင်စပြီး +X ကိုကြည့်သည်။ Floor သည် မျက်လုံးအောက် 2 m။
- `table` (static) — ရှေ့ 1.2 m၊ ထိပ် z = 1.2။
- Table ပေါ်ရှိ dynamic object ခြောက်ခု: `red_box`၊ `green_sphere`၊ `blue_cylinder`၊ `heavy_box` (5 kg)၊ `small_ball` (ကန်ထွက်)၊ `plank`။
- `target_pad` (static၊ အစိမ်း) — ရှေ့ 2.4 m၊ ကြမ်းပြင်ပေါ်တွင် ပစ်ချရန်။
- `wall` (static) — ရှေ့ 4.5 m။ Ray ရပ်ပြီး ရွေး/ကိုင်မရ။
- Plugin: Physics၊ UserCommands၊ SceneBroadcaster၊ VRGrab။

`gg` သည် `worlds/vr_interaction.sdf` ရှိလျှင် ၎င်းကို default ဖွင့်သည်။ အခြား world သုံးလိုလျှင် `GZ_VR_WORLD=/path/world.sdf gg`။ `gg` က `GZ_SIM_SYSTEM_PLUGIN_PATH=$project/build` ကိုလည်း ပေးသည် (VRGrab ရှာနိုင်ရန်)။ `~/.bash_vr` နှင့် `openxr_ws/bash/` ဖိုင်နှစ်ခုကို တူအောင်ပြင်ထားသည်။

## $\color{red}{\text{ပြင်ဆင်နိုင်သောအရာ}}$

| Env | Default | အဓိပ္ပာယ် |
|---|---|---|
| `GZ_OPENXR_RAY_DISTANCE` | 10 | Select ray အရှည်ဆုံး (m) |
| `GZ_OPENXR_CONTROLS` | `config/controls.conf` | ခလုတ် mapping (မပြောင်း) |

## $\color{red}{\text{Run နည်း}}$

```bash
# build
cd /home/mr_robot/Desktop/Git/openxr_developers/openxr_ws/gz-harmonic/gazebo_openxr_step46_VR_Interaction
. "../../bash/. bash_vr_example"
bbvr
```

```bash
# GUI (Quest ကို WiVRn ဖြင့်ချိတ်ပြီးမှ)
gg
```

```bash
# CLI: interaction log ကြည့်
gg 2>&1 | grep --line-buffered -E '^\[XRSelect\]|^\[XRGrab\]|^\[XRState\]|^\[VRGrab\]'
```

```bash
# Quest မလိုဘဲ server ဘက် grab ကိုစမ်း (hold ပို့၊ release)
gz sim -s -r worlds/vr_interaction.sdf &
gz topic -t /xr/grab/hold -m gz.msgs.Pose -p 'name:"red_box" position{x:0.5 z:1.6} orientation{w:1}'
gz topic -t /xr/grab/release -m gz.msgs.StringMsg -p 'data:"red_box"'
```

```bash
ctest --test-dir build --output-on-failure
```

## $\color{red}{\text{စမ်းသပ်မှု}}$

- `VRGrabSystemTest` (headless `TestFixture`) — eligible စာရင်း၊ ကိုင်စဉ် 1 s ဆင်းမကျ၊ static model ကို မကိုင်၊ အနားယူ release၊ လက်ဦးနှုန်းဖြင့်ပစ်၊ timeout release (velocity 0)။
- `XRInteractionManagerTest` — grip သက်သက်ဖြင့် မကိုင်၊ select ပြီးမှ ကိုင်၊ ကိုင်စဉ် trigger ဖြင့် selection မပြောင်း၊ လက်နှစ်ဖက်တူ model မကိုင်၊ release sink၊ tracking ပျောက်လျှင် release မပို့၊ ineligible model သည် ray ကို ပိတ်ဆို့ပြီး hover မဖြစ်၊ max distance၊ state အတွဲအစပ်။
- `XRObjectGrabTest` — grab offset (rotation ပါ) ခုန်မထွက်၊ လက်လှည့်လျှင် object ပတ်၊ တစ်လက်တစ် model၊ moved threshold၊ state machine။
- `XRWorldBridgeTest` — plugin မရှိလျှင် set_pose၊ plugin (အတု) ရှိလျှင် hold/release topic နှင့် eligible စာရင်း။
- `XRGrabLogicTest` — `Cancel()`။
- ctest 17 ခုလုံး pass ဖြစ်သည်။

## $\color{red}{\text{Live စမ်းသပ်မှုနှင့် ကန့်သတ်ချက်}}$

- `gz sim -s -r worlds/vr_interaction.sdf` ဖြင့် server ဘက်ကို အစစ်အမှန် စမ်းပြီး: eligible စာရင်းတွင် dynamic ခြောက်ခုသာပါ၊ `/xr/grab/hold` ဖြင့် `red_box` ကို (0.5, 0, 1.6) တွင်ထားရာ z = 1.5996 (ကိုင်စဉ်မကျ)၊ release ပြီး 2 s အကြာ ကြမ်းပြင်ပေါ် ကျသည်ကို အတည်ပြုသည်။
- GUI + server (`gg` နည်း) သည် `VRGrab`၊ `GazeboOpenXR`၊ `controls.conf` ကို load လုပ်ကြောင်း log ဖြင့်အတည်ပြုသည်။
- **Quest ထဲတွင် မစမ်းရသေးပါ** (စမ်းချိန် headset adb `unauthorized`၊ OpenXR runtime မရှိ)။ Select/Grab/Release/ပစ်ခြင်း၏ ခံစားမှု၊ အမြင့်/အကွာအဝေး (table အမြင့်) ကို user ထံမှ အတည်ပြုရန်ကျန်သည်။
- ကိုင်စဉ် object သည် pose ကို အတင်းထားသဖြင့် (kinematic) အခြား object နှင့်ထိလျှင် ထိုအရာကို တွန်းထုတ်နိုင်သည်။ Contact နှင့်ပတ်သက်သော တည်ငြိမ်မှုကို Quest ထဲတွင် မစမ်းရသေးပါ။
- Release velocity သည် hold message တစ်ခုနှင့်တစ်ခုအကြား pose ကွာခြားချက်မှ တွက်သည်။ `Link::SetLinearVelocity` ကို link frame ဟု doc တွင်ဖော်ပြထားပြီး test ဖြင့်အတည်ပြုထားသည်မှာ identity orientation ရှိသော box တစ်ခုသာ။ စောင်းနေသော object ကိုပစ်လျှင် လမ်းကြောင်းမှားနိုင်ကြောင်း Quest ထဲတွင် စောင့်ကြည့်ရန်။
- Request စာသားသည် "The manager must:" တွင်ပြတ်သွားသဖြင့် State list၊ architecture နှင့် ရှေ့ပိုင်း requirement များအတိုင်းသာ ဆက်လုပ်ထားသည်။
