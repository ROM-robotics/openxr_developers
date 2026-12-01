# $\color{#00c853}{\text{Step 13 လုပ်ဆောင်မှုမှတ်တမ်း}}$

## $\color{red}{\text{ရည်ရွယ်ချက်}}$

[readme/gz-harmonic/13_ControllerDetection&Action.md](../../../readme/gz-harmonic/13_ControllerDetection&Action.md) ထဲက Controller Action Set၊ Grip/Aim Pose၊ Trigger နှင့် `XRRuntime` lifecycle ချိတ်ဆက်မှုကို အကောင်အထည်ဖော်ပြီး စစ်ဆေးထားသည်။ Step 11 project ကို အခြေခံကူးယူထားသည့် Step 13 project သီးခြားတွင် ပြင်ဆင်ထားပြီး Step 11 မူရင်းကို မပြင်ဆင်ထားပါ။

## $\color{red}{\text{ပြင်ဆင်ထားသည့်အရာများ}}$

- `include/XRInput.hh` နှင့် `src/XRInput.cc` တွင် left/right hand အတွက် grip pose၊ aim pose၊ trigger float action နှင့် action state update ကို ထည့်ထားသည်။
- `XRRuntime::Initialize()` တွင် OpenXR instance ဖန်တီးပြီးနောက် action set ကို initialize လုပ်ထားသည်။
- `CreateSessionFromCurrentContext()` တွင် session ဖန်တီးပြီးနောက် `xrBeginSession()` မဖြစ်မီ action set attach လုပ်ပြီး grip/aim action space များကို ဖန်တီးထားသည်။
- `BeginXRFrame()` တွင် `predictedDisplayTime` နှင့် `localSpace_` ကိုအသုံးပြုပြီး controller state update လုပ်သည်။ Tracking/action update အမှားကို diagnostic အဖြစ်သာထုတ်ပြီး VR frame ကို မရပ်စေပါ။
- ပထမ `xrSyncActions()` ပြီးချိန်နှင့် interaction profile ပြောင်းသည့် event တွင် ဘယ်/ညာ controller အတွက် runtime ကအသုံးပြုနေသော profile path ကို log ထုတ်သည်။
- Runtime က `XR_META_touch_controller_plus` ကြေညာထားလျှင် instance extension ကို enable လုပ်ပြီး `/interaction_profiles/meta/touch_controller_plus` အတွက် Touch Plus grip/aim/trigger bindings ကိုပါ အကြံပြုသည်။ Oculus Touch compatibility binding ကိုလည်း ဆက်ထားသည်။
- Session မဖျက်မီ controller action space များကို၊ instance မဖျက်မီ action များနှင့် action set ကို cleanup လုပ်သည်။
- `XRRuntimeSwapchainTest` ၏ fake OpenXR runtime တွင် XRInput API များအတွက် mock ထည့်ပြီး teardown အစီအစဉ်ကိုပါ စစ်ထားသည်။

## $\color{red}{\text{စမ်းသပ်မှု}}$

Step 13 project root (`openxr_ws/gz-harmonic/gazebo_openxr_step13_Controller_SubSystem/`) မှ အောက်ပါ command များကို run လုပ်ခဲ့သည်။

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j8
ctest --test-dir build --output-on-failure
```

- CMake configure နှင့် full build အောင်မြင်သည်။ `GazeboOpenXR`, `XRInput.cc` ပါသော plugin၊ runtime test နှင့် အခြား executable များ compile/link အောင်မြင်သည်။
- `XRRuntimeSwapchainTest` အောင်မြင်သည်။ Fake runtime ဖြင့် action setup၊ session attach၊ frame update နှင့် controller space များကို session မတိုင်မီဖျက်သည့် cleanup order ကို ဖြတ်သန်းစစ်ဆေးထားသည်။
- Fake runtime က Meta Touch Plus extension ကြေညာသည့်အခြေအနေတွင် extension ကို enable လုပ်ပြီး Meta profile binding အကြံပြုကြောင်းကိုလည်း စစ်ဆေးထားသည်။
- `ctest` စုစုပေါင်းတွင် `XRRuntimeSwapchainTest` pass ဖြစ်သည်။ `GuiLayoutTest` သည် `/home/mr_robot/.gz/auto_default.log` ဖွင့်မရခြင်းနှင့် `getifaddrs` error ကြောင့် ဤ sandbox ပတ်ဝန်းကျင်တွင် fail ဖြစ်သည်။ `TextureRenderingDiagnostic`, `CoordinatedRenderGuiTest`, `TextureValidationTest` တို့သည် display/graphics ပတ်ဝန်းကျင်မရှိသဖြင့် skip ဖြစ်သည်။

## $\color{red}{\text{Quest 3S လက်တွေ့စမ်းသပ်မှု}}$

Meta Quest 3S နှင့် WiVRn ကို ချိတ်ဆက်ပြီး Gazebo မှ `Start VR Session` နှိပ်ကာ စမ်းသပ်ခဲ့သည်။ စတင်ချိန်တွင် ဘယ်/ညာ interaction profile သည် `<none>` ဖြစ်ပြီး grip/aim pose များ invalid ဖြစ်နေခဲ့သည်။ နောက်ပိုင်း runtime က `/interaction_profiles/meta/touch_controller_plus` ကို ဘယ်/ညာနှစ်ဖက်လုံးအတွက် active လုပ်ပေးခဲ့သည်။

- ဘယ်/ညာ controller နှစ်ဖက်လုံးအတွက် `gripValid=1` နှင့် `aimValid=1` ရရှိခဲ့သည်။ Controller ရွှေ့သည့်အခါ pose position/orientation တန်ဖိုးများ ပြောင်းလဲသည်။
- Trigger action နှစ်ဖက်လုံး active ဖြစ်သည် (`triggerActive=1`)။ ညာဘက် trigger ကိုနှိပ်သည့်အချိန် `trigger=1` ရရှိခဲ့ပြီး မနှိပ်ထားချိန် `trigger=0` ဖြစ်သည်။
- ထို့ကြောင့် Touch Plus profile binding၊ controller pose tracking နှင့် trigger input တို့ကို physical headset ပေါ်တွင် အတည်ပြုနိုင်ခဲ့သည်။

## $\color{red}{\text{Controller log ကို သီးသန့်ကြည့်ခြင်း}}$

Controller-only log command နှင့် run လုပ်ပုံကို [Step 13 controller guide](../../../readme/gz-harmonic/13_ControllerDetection&Action.md) တွင် စုစည်းထားသည်။ Gazebo ကို `actor.sdf` ရှိသော directory မှ run လုပ်ပြီး `GZ_GUI_PLUGIN_PATH` တွင် Step 13 build directory ၏ absolute path ကို သုံးပါ။

## $\color{red}{\text{သက်ဆိုင်ရာဖိုင်များ}}$

- [readme/gz-harmonic/13_ControllerDetection&Action.md](../../../readme/gz-harmonic/13_ControllerDetection&Action.md) — Step 13 လိုအပ်ချက်နှင့် integration အစီအစဉ်။
- [include/XRInput.hh](./include/XRInput.hh) — XRInput API နှင့် controller state။
- [src/XRInput.cc](./src/XRInput.cc) — OpenXR action၊ pose၊ trigger နှင့် profile diagnostic implementation။
- [include/XRRuntime.hh](./include/XRRuntime.hh) — Runtime ထဲရှိ XRInput ownership။
- [src/XRRuntime.cc](./src/XRRuntime.cc) — XR lifecycle ချိတ်ဆက်မှု။
- [CMakeLists.txt](./CMakeLists.txt) — plugin နှင့် runtime test အတွက် source/link စာရင်း။
- [tests/XRRuntimeSwapchainTest.cc](./tests/XRRuntimeSwapchainTest.cc) — Mock OpenXR runtime test။

STEP13_DIR="/home/mr_robot/Desktop/Git/openxr_developers/openxr_ws/gz-harmonic/gazebo_openxr_step13_Controller_SubSystem"

GZ_GUI_PLUGIN_PATH="$STEP13_DIR/build" \
gz sim --force-version 8 -v 4 actor.sdf 2>&1 |
tee /tmp/gz-vr.log |
grep --line-buffered -E '^\[XRInput\]|^\[XRRuntime\] Controller diagnostic failed'
