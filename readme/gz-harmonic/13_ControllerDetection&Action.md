# $\color{#00c853}{\text{Step 13 Controller Detection and Action}}$

## $\color{red}{\text{ရည်ရွယ်ချက်}}$

Meta Quest 3S Touch Plus controller နှစ်ဖက်၏ grip/aim pose နှင့် trigger input ကို OpenXR action system မှတစ်ဆင့် ရယူပြီး `XRRuntime` frame loop နှင့် ချိတ်ဆက်ထားသည်။ Controller pose ကို Gazebo world ထဲတွင် ပြသခြင်းနှင့် object interaction သည် နောက်အဆင့်လုပ်ငန်းဖြစ်သည်။

## $\color{red}{\text{ရရှိသော data}}$

| Controller | Pose | Input |
|---|---|---|
| Left | Grip position/orientation၊ aim position/orientation၊ validity | Trigger active နှင့် 0–1 တန်ဖိုး |
| Right | Grip position/orientation၊ aim position/orientation၊ validity | Trigger active နှင့် 0–1 တန်ဖိုး |

`gripValid` နှင့် `aimValid` သည် OpenXR က position နှင့် orientation နှစ်ခုလုံး valid ဟုပေးမှ `1` ဖြစ်သည်။ `triggerActive=1 trigger=0` ဆိုသည်မှာ input action ရရှိနေပြီး trigger ကို မနှိပ်ထားခြင်းဖြစ်သည်။

## $\color{red}{\text{Lifecycle ချိတ်ဆက်မှု}}$

1. OpenXR instance ဖန်တီးပြီးနောက် `XRInput::Initialize()` က action set၊ grip/aim pose action၊ trigger action နှင့် profile binding များကို ဖန်တီးသည်။
2. Session ဖန်တီးပြီး `xrBeginSession()` မခေါ်မီ `XRInput::AttachSession()` က action set ကို attach လုပ်ပြီး grip/aim action space များဖန်တီးသည်။
3. Render လုပ်မည့် frame တိုင်း `xrSyncActions()`၊ `xrGetActionStatePose()`၊ `xrLocateSpace()` နှင့် `xrGetActionStateFloat()` ဖြင့် state ဖတ်သည်။ Pose မရသည့်အခါ XR session ကို မပိတ်ဘဲ diagnostic ထုတ်သည်။
4. Session မဖျက်မီ action space များ၊ instance မဖျက်မီ action များနှင့် action set ကို သန့်ရှင်းဖျက်သည်။

WiVRn က `XR_META_touch_controller_plus` extension ကိုကြေညာလျှင် ထို extension ကို enable လုပ်ပြီး `/interaction_profiles/meta/touch_controller_plus` binding ကို အကြံပြုသည်။ `/interaction_profiles/oculus/touch_controller` compatibility binding ကိုလည်း ထည့်ထားသည်။ Runtime က လက်ရှိအသုံးပြုနေသော profile ကို log ထုတ်သည်။

Implementation: [XRInput.hh](../../openxr_ws/gz-harmonic/gazebo_openxr_step13_Controller_SubSystem/include/XRInput.hh), [XRInput.cc](../../openxr_ws/gz-harmonic/gazebo_openxr_step13_Controller_SubSystem/src/XRInput.cc), [XRRuntime.cc](../../openxr_ws/gz-harmonic/gazebo_openxr_step13_Controller_SubSystem/src/XRRuntime.cc).

## $\color{red}{\text{စမ်းသပ်ရလဒ်}}$

Quest 3S နှင့် WiVRn ဖြင့် စမ်းသပ်ရာတွင် startup အစပိုင်း၌ profile `<none>` နှင့် pose invalid ဖြစ်ခဲ့သည်။ နောက်ပိုင်း ဘယ်/ညာ profile နှစ်ခုလုံး `/interaction_profiles/meta/touch_controller_plus` ဖြစ်လာပြီး controller နှစ်ဖက်လုံး၏ `gripValid=1`, `aimValid=1` နှင့် pose တန်ဖိုးများ ရရှိခဲ့သည်။ ညာဘက် trigger ကိုနှိပ်သည့်အချိန် `trigger=1` ကိုလည်း တွေ့ခဲ့သည်။ ထို့ကြောင့် controller tracking နှင့် trigger input ကို လက်တွေ့ headset ပေါ်တွင် အတည်ပြုထားသည်။

သက်ဆိုင်ရာ log များ:

```text
[XRInput] Meta Touch Plus bindings ready
[XRInput] Action set attached, controller spaces ready
[XRInput] Left interaction profile: /interaction_profiles/meta/touch_controller_plus
[XRInput] Right interaction profile: /interaction_profiles/meta/touch_controller_plus
[XRInput] Left gripValid=1 ... aimValid=1 ... triggerActive=1 trigger=0
[XRInput] Right gripValid=1 ... aimValid=1 ... triggerActive=1 trigger=1
```

`interaction profile: <none>` နှင့် validity `0` သည် startup အစပိုင်းတွင်လည်း တွေ့ခဲ့ပြီး နောက်ပိုင်း active profile နှင့် valid pose များ ရလာသည်။ ပြန်လည်စမ်းသပ်ရာတွင်လည်း အဲဒီအခြေအနေ ကြာရှည်ဖြစ်နေပါက controller profile နှင့် validity လိုင်းများကို ဆက်စစ်ပါ။

## $\color{red}{\text{Build နှင့် run}}$

Step 13 project root မှ build လုပ်ပါ။ `actor.sdf` ရှိသည့် directory မှ run လုပ်ပါ။ အောက်ပါ command သည် `[XRInput]` diagnostic နှင့် controller update error များကိုသာ terminal တွင်ပြသည်။

```bash
STEP13_DIR="/home/mr_robot/Desktop/Git/openxr_developers/openxr_ws/gz-harmonic/gazebo_openxr_step13_Controller_SubSystem"
cd "$STEP13_DIR"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
flatpak run io.github.wivrn.wivrn >/tmp/wivrn.log 2>&1 &
sleep 5
GZ_GUI_PLUGIN_PATH="$STEP13_DIR/build" gz sim --force-version 8 -v 4 actor.sdf 2>&1 |
  grep --line-buffered -E '^\[XRInput\]|^\[XRRuntime\] Controller diagnostic failed'
```

`[XRInput]` diagnostic ကို တစ်စက္ကန့်လျှင် တစ်ကြိမ် ထုတ်သည်။

## $\color{red}{\text{ဆက်စပ်ဖိုင်များ}}$

- [Step 13 implementation history](../../openxr_ws/gz-harmonic/gazebo_openxr_step13_Controller_SubSystem/Step13_history.md) — ပြင်ဆင်မှု၊ build/test နှင့် Quest 3S လက်တွေ့စမ်းသပ်မှုမှတ်တမ်း။
- [INTEGRATION.md](../../openxr_ws/gz-harmonic/gazebo_openxr_step13_Controller_SubSystem/Step39_XRInput_AKM/step39_controller/INTEGRATION.md) — `XRInput` API အသုံးပြုရန် integration ရည်ညွှန်းချက်။
