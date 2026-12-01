# $\color{#00c853}{\text{Quest Pose ကို Gazebo Actor နှင့် Stereo Cameras သို့ ချိတ်ခြင်း}}$

Project: [openxr_ws/gz-harmonic/gazebo_openxr_step11_continuous_stereo_rendering](../../openxr_ws/gz-harmonic/gazebo_openxr_step11_continuous_stereo_rendering)。

Quest ၏ head tracking data ကို Gazebo world တွင် actor head pose နှင့် eye-local stereo camera pose များအဖြစ် ပြောင်းရန် အောက်ပါ transform pipeline ကို အဆင့်ဆင့် အသုံးပြုရမည်။

## $\color{red}{\text{ပန်းတိုင်}}$

Quest ရွေ့သည့်အတိုင်း—

- Gazebo actor ၏ head/root pose ရွေ့ရမည်။
- Left eye camera pose ပြောင်းရမည်။
- Right eye camera pose ပြောင်းရမည်။
- Actor နှင့် stereo camera များ၏ relative pose ကို တစ်သမတ်တည်း ထိန်းရမည်။
- OpenXR tracking မမှန်ကန်သည်အထိ camera/actor pose ကို update မလုပ်ရ။

```mermaid
flowchart TD
    Quest["Quest tracking sensors"]
    Runtime["XRRuntime / xrLocateViews"]
    Validity["position and orientation validity"]
    EyeViews["left and right eye XrView poses"]
    Midpoint["HMD midpoint pose"]
    Conversion["OpenXR to Gazebo FLU conversion"]
    Relative["relative pose from Quest neutral"]
    Baseline["Quest to actor baseline alignment"]
    ActorHead["actor head world pose"]
    EyeLocal["actor left and right eye offsets"]
    Stereo["world stereo camera poses"]
    Actor["actor root and head animation pose"]
    Render["Gazebo eye rendering"]

    Quest --> Runtime
    Runtime --> Validity
    Validity --> EyeViews
    EyeViews --> Midpoint
    Midpoint --> Conversion
    Conversion --> Relative
    Relative --> Baseline
    Baseline --> ActorHead
    ActorHead --> EyeLocal
    EyeLocal --> Stereo
    ActorHead --> Actor
    Stereo --> Render

    classDef blue fill:#90caf9,stroke:#1565c0,color:#102a43
    classDef green fill:#a5d6a7,stroke:#2e7d32,color:#102a19
    classDef gray fill:#e0e0e0,stroke:#616161,color:#212121

    class Quest,Runtime blue
    class Validity,EyeViews,Midpoint,Conversion,Relative,Baseline,ActorHead green
    class EyeLocal,Stereo,Actor,Render gray
```

## $\color{red}{\text{Stage 1: Coordinate Frame တစ်ခုကို FLU အဖြစ် သတ်မှတ်ခြင်း}}$

Gazebo တွင် right-handed FLU ကို သုံးသည်—

```text
+X: forward
+Y: left
+Z: up
```

Actor.sdf ၏ actor root၊ actor head၊ eye socket၊ Quest transform အားလုံးကို မူရင်း frame နှင့် local frame ကွဲမနေစေရန် ထိုအတိုင်း ဆက်လက် သတ်မှတ်သင့်သည်။

## $\color{red}{\text{Stage 2: Neutral Poses ကို ဖမ်းခြင်း}}$

Application စတင်ပြီး ပထမ valid tracking pose ရသည်နှင့်—

```cpp
std::optional<gz::math::Pose3d> neutralQuestPose;
std::optional<gz::math::Pose3d> neutralActorPose;
```

ကို initialize လုပ်ရမည်။

- `neutralQuestPose`: ပထမ valid Quest head pose။
- `neutralActorPose`: ထို pose နှင့် align လုပ်ရန် သတ်မှတ်ထားသော actor head pose။

Transform အသစ်ကို—

$$
T_{relative}=T_{neutralQuest}^{-1}T_{currentQuest}
$$

Formula အရ တွက်ရမည်။

Quest မှ ပထမ valid pose က recenter သွားပါက neutral pose ကို reset ပြန်လုပ်ရမည်။

## $\color{red}{\text{Stage 3: xrLocateViews မှ Raw Data ရယူခြင်း}}$

[XRRuntime.cc](../../openxr_ws/gz-harmonic/gazebo_openxr_step11_continuous_stereo_rendering/src/XRRuntime.cc) ၏ `xrLocateViews()` မှ—

```cpp
XrView views[2];
XrViewState state;

XrPosef leftEye = views[0].pose;
XrPosef rightEye = views[1].pose;
```

ကို ရရှိသည်။

Pose တစ်ခုတွင်—

```cpp
position    // XrVector3f: x, y, z
orientation // XrQuaternionf: w, x, y, z
```

ပါဝင်သည်။

အနည်းဆုံးလိုအပ်သော validity flags—

```cpp
XR_VIEW_STATE_POSITION_VALID_BIT
XR_VIEW_STATE_ORIENTATION_VALID_BIT
```

ကို စစ်ရမည်။

## $\color{red}{\text{Stage 4: Eye Poses နှင့် HMD Center Pose}}$

Stereo view pose နှစ်ခုကနေ approximate HMD center တွက်သည်—

$$
P_{HMD}=\frac{P_{leftEye}+P_{rightEye}}{2}
$$

ဥပမာ—

```cpp
XrPosef hmdPose = leftEye;

hmdPose.position.x = 0.5f *
    (leftEye.position.x + rightEye.position.x);

hmdPose.position.y = 0.5f *
    (leftEye.position.y + rightEye.position.y);

hmdPose.position.z = 0.5f *
    (leftEye.position.z + rightEye.position.z);
```

Head orientation အတွက် left eye orientation သို့မဟုတ် averaged orientation ကို သုံးနိုင်သည်။

## $\color{red}{\text{Stage 5: OpenXR Pose ကို Gazebo FLU သို့ ပြောင်းခြင်း}}$

[XRPoseConverter.hh](../../openxr_ws/gz-harmonic/gazebo_openxr_step11_continuous_stereo_rendering/include/XRPoseConverter.hh) ရှိ conversion—

```cpp
GazeboPosition.x = -OpenXRPosition.z;
GazeboPosition.y = -OpenXRPosition.x;
GazeboPosition.z =  OpenXRPosition.y;
```

အားလုံးတွင် သုံးသည်—

$$
P_{FLU}=(-P_z,-P_x,P_y)
$$

Orientation ကိုတော့—

$$
q_{FLU}=q_Cq_{XR}q_C^{-1}
$$

ဖြင့် ပြောင်းသည်။

လက်ရှိ constant basis quaternion—

```text
qC = (0.5, 0.5, -0.5, -0.5)
```

ကို သုံးထားသည်။

## $\color{red}{\text{Stage 6: Relative Head Motion တွက်ခြင်း}}$

Current pose မှ neutral pose ကို နုတ်သည်—

$$
P_{relative}=P_{current}-P_{neutral}
$$

$$
R_{relative}=R_{neutral}^{-1}R_{current}
$$

Gazebo ရေးရာ—

```cpp
const auto relativePosition =
    currentPosition - neutralQuestPosition;

const auto relativeRotation =
    neutralQuestRotation.Inverse() * currentRotation;

relativeRotation.Normalize();
```

## $\color{red}{\text{Stage 7: Quest Pose ကို Actor World Pose သို့ Map ချိတ်ခြင်း}}$

Actor neutral position နှင့် neutral orientation ကို baseline အဖြစ် သုံးရမည်—

$$
P_{actorHead}=P_{neutralActor}
+R_{neutralActor}P_{relative}
$$

$$
q_{actorHead}=q_{neutralActor}q_{relative}
$$

အနေနဲ့ actor world head pose ကို ရရှိသည်—

```text
T_actorHead = T_actorNeutral * T_questRelative
```

## $\color{red}{\text{Stage 8: Actor Eye Local Poses}}$

Actor head coordinate local frame ထဲတွင် eye socket သို့မဟုတ် fallback eye positions သတ်မှတ်သည်—

```text
Left eye local pose  = (0, +halfIPD, 0)
Right eye local pose = (0, -halfIPD, 0)
```

လက်ရှိ fallback IPD—

```text
64 mm total IPD
32 mm left/right offset
```

ဖြစ်သည်။

အကောင်းဆုံး implementation အတွက်−

```cpp
gz::math::Pose3d leftEyeLocalPose;
gz::math::Pose3d rightEyeLocalPose;
```

ကို actor.sdf ၏ မျက်လုံး socket geometry မှ တိုက်ရိုက်သတ်မှတ်သင့်သည်။

## $\color{red}{\text{Stage 9: World Stereo Eye Poses တွက်ခြင်း}}$

Local eye transform နှင့် actor head/world transform ကို ပေါင်းသည်—

$$
T_{leftWorld}=T_{actorHead}T_{leftEyeLocal}
$$

$$
T_{rightWorld}=T_{actorHead}T_{rightEyeLocal}
$$

Gazebo style code—

```cpp
const auto leftEyeWorldPose =
    actorHeadWorldPose * leftEyeLocalPose;

const auto rightEyeWorldPose =
    actorHeadWorldPose * rightEyeLocalPose;
```

တိကျမှုအတွက် actor head transform ကိုသာ မဟုတ်ဘဲ actor root transform ထဲကနေ head joint transform ကိုလည်း ထည့်သွင်းသင့်သည်။

## $\color{red}{\text{Stage 10: Actor Pose ကို Update လုပ်ခြင်း}}$

Gazebo API အလိုက်—

```cpp
actor->SetWorldPose(actorHeadWorldPose);
```

သို့မဟုတ် actor head joint pose ကို update လုပ်ရမည်။

Actor root ကို ရွေ့ရန်လိုပါက—

```text
ActorRootWorld = baselineRootWorld * QuestRelativeWorld
```

အဖြစ် သတ်မှတ်နိုင်သည်။

## $\color{red}{\text{Stage 11: Stereo Cameras ကို Update လုပ်ခြင်း}}$

[XRCamera.cc](../../openxr_ws/gz-harmonic/gazebo_openxr_step11_continuous_stereo_rendering/src/XRCamera.cc) အတွင်း—

```cpp
leftEye_->SetWorldPose(leftEyeWorldPose);
rightEye_->SetWorldPose(rightEyeWorldPose);
```

အနေဖြင့် update လုပ်ပြီး—

```cpp
scene_->PreRender();
leftEye_->Render();
rightEye_->Render();
leftEye_->PostRender();
rightEye_->PostRender();
scene_->PostRender();
```

ကို ဆက် render လုပ်ရမည်။

## $\color{red}{\text{Stage 12: Swapchain Texture ကို Copy/Submit လုပ်ခြင်း}}$

Stereo camera render ပြီးနောက်—

- Left texture ID ရယူသည်။
- Right texture ID ရယူသည်။
- Texture validation လုပ်သည်။
- OpenXR swapchains သို့ copy လုပ်သည်။
- Stereo projection layer submit လုပ်သည်။

Step 11 လက်ရှိ loop အတွက် [XRRuntime.cc](../../openxr_ws/gz-harmonic/gazebo_openxr_step11_continuous_stereo_rendering/src/XRRuntime.cc) ရှိ `RenderFrame()` သည် valid pose ရပြီးနောက် texture copy နှင့် projection submission လုပ်သည်။

## $\color{red}{\text{လိုအပ်မည့် State Variables}}$

[XRCamera.hh](../../openxr_ws/gz-harmonic/gazebo_openxr_step11_continuous_stereo_rendering/include/XRCamera.hh) တွင် သိုလှောင်ရန်—

```cpp
std::optional<gz::math::Pose3d> neutralQuestPose;
std::optional<gz::math::Pose3d> neutralActorPose;

gz::math::Pose3d actorRootWorldPose;
gz::math::Pose3d actorHeadWorldPose;
gz::math::Pose3d leftEyeLocalPose;
gz::math::Pose3d rightEyeLocalPose;

gz::rendering::ActorPtr actor;
```

ကို ထည့်ရန် အဆင်ပြေသည်။

## $\color{red}{\text{လိုအပ်မည့် Functions}}$

[XRCamera.cc](../../openxr_ws/gz-harmonic/gazebo_openxr_step11_continuous_stereo_rendering/src/XRCamera.cc) တွင် functions များကို—

```cpp
bool UpdateTrackedPose(const XrPosef &headPose);
bool UpdateTrackedActor(const XrPosef &headPose);
bool UpdateActorEyeCameras();
void ResetTrackingBaseline();
```

အဖြစ် ခွဲနိုင်သည်။

အဓိက responsibilities—

- `UpdateTrackedPose`: Quest relative pose တွက်ခြင်း။
- `UpdateTrackedActor`: actor head/root pose တွက်ခြင်း။
- `UpdateActorEyeCameras`: stereo camera world pose တွက်ခြင်း။
- `ResetTrackingBaseline`: recenter/LOCAL origin ပြောင်းလျှင် neutral ပြန်ဖမ်းခြင်း။

## $\color{red}{\text{Tracking အခြေအနေ Loss Handling}}$

Position/orientation validity မရှိပါက—

- Actor pose update မလုပ်ရ။
- Stereo camera pose ကိုလည်း မပြောင်းရ။
- မကြာမီ ပျောက်သွားသော tracking အသစ်မဟုတ်သော pose ကို မသုံးရ။
- UI/terminal တွင် `Tracking unavailable` ပြရမည်။

OpenXR `LOCAL` reference origin ပြန် recenter လျှင်—

- VR session ကို restart သင့်သည်။
- Neutral Quest/Actor pose ကို reset လုပ်သင့်သည်။
- Calibration hold/result များကို ပြန်စစ်/ပြန်ဖမ်းသင့်သည်။

## $\color{red}{\text{အားနည်းချက်နှင့် ကန့်သတ်ချက်}}$

Quest raw tracking pose သက်သက်ဖြင့် actor geometry အပြည့်အဝ align လုပ်မည်ဆိုလျှင် actor ၏—

- Head bone
- Neck bone
- Eye socket
- Body scale
- World frame

တို့ကို Gazebo model ဆီကတိတိသိရမည်။

အတိအကျ actor eye pose မရသေးပါက OpenXR left/right eye view pose ကို fallback head midpoint/head orientation နှင့် ±32 mm IPD ဖြင့် ခန့်မှန်းစမ်းသပ်နိုင်သည်။
