# Step 32D: Quest AutoCalibration integration (AKM markers)

## Files inspected
- The uploaded `XRRuntime.cc` is available and has `LocateStereoViews` returning `ViewLocationResult::Ready`.
- `GazeboOpenXR.hh`, `GazeboOpenXR.cc`, `GazeboOpenXR.qml`, `CMakeLists.txt`, `XRRuntime.hh`, and `XRPoseConverter.hh` were **not** supplied in this turn. This package includes integration snippets instead of guessing full replacement files.

## 0. Preserve the working VR implementation

```bash
cp -a gazebo_openxr_step11_continuous_stereo_rendering gazebo_openxr_before_calibration
```

## 1. Install new files
- `include/QuestCalibration.hh` -> project's `include/`
- `src/QuestCalibration.cc` -> project's `src/`
- Keep `XRPoseConverter.hh` with the **existing** OpenXR-to-FLU mapping: position `{-p.z,-p.x,p.y}` and basis quaternion `(0.5,0.5,-0.5,-0.5)`.

## 2. `XRRuntime.hh` new tracking callback

Add these includes at the top (no duplicates):

```cpp
// AKM ADD
#include <functional>
// AKM END
```

In public section:

```cpp
// AKM ADD
void SetCalibrationPoseObserver(std::function<void(const XrPosef&)> cb)
{
    calibrationPoseObserver_ = std::move(cb);
}
// AKM END
```

In private section:

```cpp
// AKM ADD
std::function<void(const XrPosef&)> calibrationPoseObserver_;
// AKM END
```

Add `<utility>` if needed for std::move. All calls are performed on same rendering thread as `LocateStereoViews`.

## 3. `XRRuntime.cc`: observer call after tracking-validity check

In `XRRuntime::LocateStereoViews`, immediately after:

```cpp
if ((state.viewStateFlags & required) != required)
{
    return ViewLocationResult::TrackingUnavailable;
}
```

add:

```cpp
// AKM ADD
if (calibrationPoseObserver_)
{
    // Stereo eye midpoint gives approximate HMD center position.
    // Use left eye orientation; typically the two view orientations coincide.
    XrPosef head = views[0].pose;
    head.position.x = 0.5f * (views[0].pose.position.x + views[1].pose.position.x);
    head.position.y = 0.5f * (views[0].pose.position.y + views[1].pose.position.y);
    head.position.z = 0.5f * (views[0].pose.position.z + views[1].pose.position.z);
    calibrationPoseObserver_(head);
}
// AKM END
```

IMPORTANT: call the observer only **after** the validity-bit check. The callback currently samples `LOCAL` tracking space, as established in the uploaded XRRuntime.cc. `LOCAL` may recenter; cancel and restart calibration if the runtime recenters.

## 4. `GazeboOpenXR.hh`: expose buttons and polling

Add to includes:

```cpp
// AKM ADD
#include "QuestCalibration.hh"
// AKM END
```

Add under existing `public:` section (do not add a second `Q_OBJECT`):

```cpp
// AKM ADD
Q_INVOKABLE void calibirateQuest();
Q_INVOKABLE void calibrationReady();
Q_INVOKABLE void calibrationCancel();
Q_INVOKABLE void calibrationUiTick();
Q_INVOKABLE QString calibrationInstruction() const;
Q_INVOKABLE QString calibrationStatus() const;
Q_INVOKABLE QString calibrationPhase() const;
Q_INVOKABLE int calibrationStateNumber() const;
Q_INVOKABLE int calibrationSeconds() const;
Q_INVOKABLE QString calibrationReportPath() const;
// AKM END
```

Add under `private:`:

```cpp
// AKM ADD
QuestCalibration calibration_;
// AKM END
```

## 5. `GazeboOpenXR.cc`: method implementations

```cpp
// AKM ADD
void GazeboOpenXR::calibirateQuest()
{
    // Start only if the VR session is alive and tracking is available.
    if (!runtime_.IsSessionRunning()) {
        PostStatus("Please start VR Session before calibration");
        return;
    }
    calibration_.calibirateQuest();
}
void GazeboOpenXR::calibrationReady() { calibration_.ReadyForState(); }
void GazeboOpenXR::calibrationCancel() { calibration_.Cancel(); }
void GazeboOpenXR::calibrationUiTick() { calibration_.Tick(); }
QString GazeboOpenXR::calibrationInstruction() const
{ return QString::fromStdString(calibration_.GetSnapshot().instruction); }
QString GazeboOpenXR::calibrationStatus() const
{ return QString::fromStdString(calibration_.GetSnapshot().status); }
QString GazeboOpenXR::calibrationPhase() const
{ return QString::fromStdString(calibration_.GetSnapshot().phase); }
int GazeboOpenXR::calibrationStateNumber() const
{ return calibration_.GetSnapshot().state; }
int GazeboOpenXR::calibrationSeconds() const
{ return calibration_.GetSnapshot().seconds; }
QString GazeboOpenXR::calibrationReportPath() const
{ return QString::fromStdString(calibration_.GetSnapshot().resultPath); }
// AKM END
```

Register the observer ONCE, **after** `GazeboOpenXR` and its member `calibration_` have been constructed, e.g. inside the existing constructor body (the exact location depends on your current class):

```cpp
// AKM ADD
runtime_.SetCalibrationPoseObserver([this](const XrPosef& headPose) {
    calibration_.AddOpenXRPose(headPose);
});
// AKM END
```

Do **not** access QML objects in this observer: it runs on the rendering thread.

## 6. QML

Add the contents of `qml/AutoCalibrationPanel.qml.txt` DIRECTLY under the **STOP CONTINUOUS TEST** button, inside its existing ColumnLayout / layout container. The snippet assumes that QML calls its plugin object `GazeboOpenXR`; replace this object name with the exact object used in your existing button bindings. Do not add an extra top-level QML root. Text shown in QML and terminal is English for reliable code examples; replace `Step::label` strings with Burmese text if preferred.

State တစ်ခုစီအတွက် instruction ကို မစခင်ပြသည်။ အသုံးပြုသူက ကိုယ်ဟန်နေရာရောက်မှ READY နှိပ်ပြီး အဲဒီ state အတွက် count-up စသည်။ လက်ရှိသတ်မှတ်ချက်မှာ rotation အားလုံး 10 sec၊ position state အများစု 10 sec၊ neutral return state သုံးခု 5 sec ဖြစ်သည်။ အချိန်ပြည့်လျှင် နောက် state ကို terminal နှင့် QML တွင် ပြပြီး READY ကိုစောင့်သည်။ READY မနှိပ်မချင်း hold အချိန်မတွက်ပါ။

## 7. CMakeLists.txt

Add the source file to the **existing** `add_library(GazeboOpenXR ...)` source list:

```cmake
# AKM ADD
src/QuestCalibration.cc
# AKM END
```

If `gz-math7` is not already linked on `GazeboOpenXR`, add:

```cmake
# AKM ADD
find_package(gz-math7 REQUIRED)
# AKM END
```

and in its existing `target_link_libraries(GazeboOpenXR PRIVATE ...)` add:

```cmake
# AKM ADD
gz-math7::gz-math7
# AKM END
```

Ensure the project builds with **C++17** for std::filesystem:

```cmake
# AKM ADD
set_target_properties(GazeboOpenXR PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
# AKM END
```

Keep explicit MOC for `GazeboOpenXR.hh` as your existing project already does. `QuestCalibration` is plain C++, does **not** need MOC.

## 8. Build and run

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j8
```

## 9. Output storage

အောင်မြင်သော report ကို `$XDG_CONFIG_HOME/gazebo_openxr/quest_calibration.json`၊ variable မသတ်မှတ်ထားလျှင် `~/.config/gazebo_openxr/quest_calibration.json` တွင်သိမ်းသည်။ လက်ရှိ run ၏ partial report ကို calibration စချိန်မှစ၍ state တစ်ခုပြီးတိုင်း `quest_calibration_last_attempt.json` သို့ ပြန်ရေးသိမ်းသည်။ Reject ဖြစ်သော hold များ၏ sample count နှင့် stability ကိုလည်း ထိုဖိုင်တွင် ထည့်သည်။ Run ကို cancel လုပ်ခြင်း သို့မဟုတ် application ပိတ်ခြင်းဖြစ်ပါက ပြီးပြီးသား state data ကျန်မည်။ `XDG_CONFIG_HOME` မသတ်မှတ်ထားသည့် shell တွင် `$XDG_CONFIG_HOME/...` ကို တိုက်ရိုက်ရိုက်ပါက `/gazebo_openxr/...` ဖြစ်နိုင်သည်။ အဲဒီအခါ `~/.config/gazebo_openxr/quest_calibration_last_attempt.json` ကိုစစ်ပါ၊ သို့မဟုတ် QML/terminal ပြသော `resultPath` ကိုသုံးပါ။

အရင် successful JSON ကို အစားထိုးမီ `quest_calibration.json.bak` အဖြစ် backup လုပ်သည်။ Report တွင် FLU mean tracking pose, axis delta, sample count, stability, LOCAL tracking-space, timestamp နှင့် validation state ပါသည်။ Raw sensor history နှင့် user ID မသိမ်းပါ။ အချက်အလက်များကို Gazebo camera တွင် အလိုအလျောက် မသုံးပါ။

VR frame တစ်ခုစီတွင် `BeginXRFrame()` က predicted display time နှင့် stereo view များကို locate လုပ်သည်။ Valid view များကို Gazebo camera observer ဆီပေးပြီး camera pose/projection ကို update/render လုပ်ပြီးမှ `EndXRFrame()` က swapchain copy နှင့် projection submission ကို လုပ်သည်။ Begin အောင်မြင်သော frame တစ်ခုစီကို End တစ်ကြိမ်တိတိ ခေါ်ရသည်။ `RenderFrame()` သည် ယခင် caller များအတွက် wrapper အဖြစ်ကျန်သည်။

Gazebo camera များသည် OpenXR eye တစ်ဖက်ချင်းစီ၏ runtime pose ကို FLU ပြောင်းပြီး fixed simulation-world anchor `(0, 0, 2)` m မှာထားသည်။ ပထမ valid HMD pose ကို tracking neutral အဖြစ်ယူပြီး `Recenter VR View` ခလုတ်နှိပ်လျှင် နောက် valid pose ကို neutral အသစ်အဖြစ်ယူသည်။ Tracking pose နှင့် simulation-world anchor ကို သီးခြားထားသည်။ Eye separation ကို fixed IPD မှမယူဘဲ runtime view positions မှယူသည်။ Eye တစ်ဖက်စီ၏ OpenXR FOV မှ asymmetric projection matrix ကိုတွက်သည်။ Camera resolution ကို runtime ကပေးသော swapchain recommended dimensions နှင့်ညှိသည်။

`quest_calibration.json` သည် calibration hold များ၏ validation/report ဖြစ်ပြီး reusable rigid transform မသိမ်းထားပါ။ ထို့ကြောင့် runtime world anchor ကို calibration JSON မှ load မလုပ်ပါ။ လက်ရှိ runtime alignment သည် neutral pose နှင့် recenter flow ကိုအသုံးပြုသည်။

Runtime က `XR_FB_display_refresh_rate` extension နှင့် 90 Hz ကို advertise လုပ်မှသာ 90 Hz ကို request လုပ်သည်။ Frame log တွင် `appHz`, runtime predicted `predictedHz`, `Begin total ms`, `Camera CPU ms` တို့ကို ထုတ်ပေးသည်။ Texture blit ပြီး `glFinish()` ဖြင့် CPU ကိုမတားတော့ဘဲ `glFlush()` လုပ်သည်။ GPU time နှင့် WiVRn latency ကို headset ပေါ်တွင် တိုင်းတာရန်လိုသည်။

## 10. Safety and accuracy

- လက်ရှိ hold စုစုပေါင်းသည် **3 မိနစ် 45 စက္ကန့်** ဖြစ်ပြီး state ကြားရွှေ့ချိန် မပါသေးပါ။
- ±90-degree head pitch/roll နှင့် ±0.2m movement ကို မလုံခြုံပါက အတင်းမလုပ်ပါနှင့်။ အထူးသဖြင့် headset တပ်လျက်ရပ်နေစဉ် မလုပ်နိုင်ပါက cancel လုပ်ပါ။
- Rotation target သည် 90 degree ဖြစ်ပြီး Euler component များကို တိုက်ရိုက်မယှဉ်ဘဲ quaternion angular error ကိုစစ်သည်။ Position target သည် 0.2m ဖြစ်ပြီး target ၏ အနည်းဆုံး 65% နှင့် မျှော်မှန်း axis ၏ 1.2x dominance ကိုစစ်သည်။ Rotation-neutral တွင် orientation ကိုသာ၊ position-neutral တွင် position နှင့် orientation နှစ်ခုလုံးကိုစစ်သည်။ အောင်မြင်ခြင်းသည် arbitrary coordinate transform အပြည့်အဝရပြီဟု မဆိုလိုပါ။
- Runtime က rotation နှင့် headset position delta နှစ်ခုလုံးကို neutral pose အပေါ်မူတည်ပြီး လိုက်သည်။ `Recenter VR View` ခလုတ်က လက်ရှိ valid pose ကို neutral အသစ်အဖြစ် သတ်မှတ်သည်။ Calibration pass ဖြစ်ခြင်းသည် Gazebo scene တစ်ခုလုံးနှင့် OpenXR `LOCAL` world ကြား global origin alignment ကို အလိုအလျောက် မသတ်မှတ်ပါ။
