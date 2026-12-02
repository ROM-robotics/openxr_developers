# $\color{#00c853}{\text{Implementation History}}$

## $\color{red}{\text{Step 34–38 VR Frame Pipeline}}$


- Step 34: `XRRuntime::BeginXRFrame()` သည် frame စတင်ခြင်း၊ predicted display time နှင့် eye views ရယူခြင်း၊ camera observer ခေါ်ခြင်းကို လုပ်သည်။ `EndXRFrame()` သည် texture copy၊ projection submission နှင့် `xrEndFrame()` ကိုလုပ်သည်။ Frame API test တွင် camera observer သည် swapchain copy မတိုင်မီအလုပ်လုပ်သည်ကို စစ်ထားသည်။
- Step 35: tracking neutral pose နှင့် Gazebo world anchor `(0, 0, 2)` m ကို သီးခြားထားပြီး `Recenter VR View` ခလုတ်ထည့်ထားသည်။ Calibration JSON သည် hold validation data သာဖြစ်ပြီး reusable transform မသိမ်းထားသောကြောင့် runtime transform အဖြစ် မဖတ်ပါ။
- Step 36: fixed IPD offset ဖယ်ရှားပြီး runtime ကပေးသော left/right eye pose တစ်ခုချင်းစီဖြင့် Gazebo camera `SetWorldPose()` ကိုခေါ်သည်။
- Step 37: eye တစ်ဖက်ချင်းစီ၏ runtime FOV မှ asymmetric projection matrix တွက်ပြီး camera resolution ကို runtime swapchain recommended dimension အတိုင်းညှိသည်။
- Step 38: runtime support ရှိပါက 90 Hz ကိုတောင်းသည်၊ refresh-rate change event များနှင့် frame log တွင် app/predicted Hz၊ begin total CPU time၊ camera CPU render time ထုတ်သည်၊ texture blit တိုင်းရှိ `glFinish()` ကို `glFlush()` ဖြင့်အစားထိုးသည်။ Tracking ပျောက်သည့် frame များတွင် projection ကိုကျော်ပြီး tracking ပြန်မှန်လျှင် ဆက်လုပ်သည်။
- ထပ်စစ်ဆေးချက်: 2026-11-29 တွင် build ပြန်အောင်မြင်ပြီး CTest 5/5 ထပ်အောင်မြင်သည် (`XRRuntimeSwapchainTest`, `GuiLayoutTest`, `TextureRenderingDiagnostic`, `CoordinatedRenderGuiTest`, `TextureValidationTest`)။
- Step 35 ကန့်သတ်ချက်: calibration JSON ထဲက pose များသည် validation sample ဖြစ်ပြီး tracking origin ကိုပြောင်းသည့်အခါသုံးနိုင်မည့် calibration transform မဟုတ်ပါ။ ထို့ကြောင့် runtime က ၎င်းတို့ကို alignment အဖြစ် မဖတ်ပါ။ Runtime alignment သည် session အတွင်း recenter လုပ်ထားသော neutral pose နှင့် Gazebo world anchor ကို သုံးသည်။
- Texture diagnostic သည် frame 15 ခုကို တကယ် render လုပ်နိုင်ကြောင်းစစ်ပြီး frame အမြန်နှုန်းကို log လုပ်သည်။ Quest/WiVRn ပေါ် actual 90 Hz, frame drop, GPU/streaming latency ကို ဤ host မှာ မတိုင်းတာရသေးပါ။

## $\color{red}{\text{Step 40 Controller Visualization}}$

Project: `openxr_ws/gz-harmonic/gazebo_openxr_step40_Controller_Visualization/`။ Step 13 ကို ကူးယူပြီး ဆက်လုပ်ထားပြီး Step 13 မူရင်းကို မပြင်ပါ။ အသေးစိတ်: [readme/gz-harmonic/40_ControllerVisualization.md](./readme/gz-harmonic/40_ControllerVisualization.md)။

- `include/XRControllerMapper.hh`: controller grip/aim pose ကို `XRPoseConverter` ဖြင့် Gazebo FLU သို့ပြောင်းပြီး `worldAnchor * neutralTracking^-1` ကိုပေါင်းသည်။ Eye camera နှင့် transform တူသောကြောင့် recenter လုပ်လျှင် controller နှင့် world အတူတူ ရွှေ့သည်။
- `include/XRControllerRenderer.hh` နှင့် `src/XRControllerRenderer.cc`: hand တစ်ဖက်လျှင် body box၊ 2 m ray နှင့် tip sphere ကို Gazebo scene ထဲတွင် ဖန်တီးသည်။ ဘယ်လက်အပြာ၊ ညာလက်လိမ္မော်ရောင်၊ trigger 0.5 နှင့်အထက်တွင် ray အဝါရောင်။ Pose invalid ဖြစ်လျှင် visual ကိုဝှက်သည်။
- `XRCamera` တွင် `TrackingToWorld()`, `SetControllerStates()`, `HideControllers()` ထည့်ပြီး eye render မတိုင်မီ controller visual ကို update လုပ်သည်။ Head tracking ပျောက်လျှင် `GazeboOpenXR::OnRender()` က controller များကိုဝှက်သည်။
- Plugin auto load: `config/gui.config` (Gazebo default config + `GazeboOpenXR` floating panel) ကိုထည့်ပြီး `openxr_ws/bash/` ရှိ ဖိုင်နှစ်ခု၏ `gg` alias ကို `gg()` function အဖြစ်ပြောင်းထားသည်။ `gg` နှိပ်ရုံဖြင့် plugin ပါလာပြီး `actor.sdf` မရှိလျှင် `/home/mr_robot/we_work_with_models/actor.sdf` ကိုသုံးသည်။
- Test: `XRControllerMapperTest` (အသစ်၊ math) နှင့် `XRControllerRendererTest` (အသစ်၊ OGRE2 ဖြင့်တကယ် render လုပ်ပြီး eye image pixel စစ်သည်) ထည့်ထားသည်။ ctest 7/7 pass။
- Live စမ်းသပ်မှု (Quest + WiVRn): `gg` ဖြင့် plugin auto load ဖြစ်ကြောင်း၊ Start VR Session ပြီးနောက် `Stereo projection layer submitted` နှင့် `Submitted layers: 1` ရကြောင်း၊ `[XRController] left/right controller tracked` ပေါ်ပြီး world position သည် anchor `(0, 0, 2)` အနီးတွင် ရွှေ့လျှင်ပြောင်းကြောင်း၊ tracking ပျောက်လျှင် `controller lost; hidden` ဖြစ်ကြောင်း တွေ့ခဲ့သည်။ Trigger နှိပ်ခြင်းနှင့် Quest ထဲက visual အရောင်ကို မျက်စိဖြင့် စစ်ဆေးမှုကို user ထံမှ ထပ်အတည်ပြုရန်ကျန်သည်။
- ပတ်ဝန်းကျင်ပြဿနာ: ပထမ run တွင် `OpenGL error during before texture validation: 0x505` ကြောင့် `Stereo frame update failed` ဖြစ်ခဲ့သည်။ Step 13 build တွင်လည်း အတူတူဖြစ်သောကြောင့် Step 40 code ကြောင့်မဟုတ်ပါ။ Kernel NVIDIA driver `580.196.11` နှင့် WiVRn flatpak GL runtime `580.178.04` မကိုက်၍ WiVRn dashboard က `MesaLlvmpipe` သို့ကျခြင်းကြောင့်ဖြစ်သည်။ `org.freedesktop.Platform.GL.nvidia-580-196-11` နှင့် `GL32` ကို `flatpak install` လုပ်ပြီး WiVRn ပြန်ဖွင့်သောအခါ `NvidiaProprietary` ဖြင့် error ပျောက်သည်။
- Quest ထဲ visual စစ်ဆေးမှု (user): virtual controller နှစ်ဖက်လုံးမြင်ရပြီး လက်ရွှေ့လျှင် လိုက်ရွှေ့ကာ ray ညွှန်ပုံမှန်ကန်သည်။ သို့သော် VR world ပုံသည် ပြတ်လိုက်ပေါ်လိုက်၊ 2D flat ပုံစံ၊ upside down ဖြစ်သည်ဟု တွေ့ရသည်။
- Upside down ကို ပြင်ခဲ့သည်: `XRCamera::UpdateTrackedViews()` သည် neutral pose ကို ပထမဆုံး tracked frame ၏ pose အပြည့်အစုံ (pitch/roll ပါ) ဖြင့်မှတ်ထားသောကြောင့် headset ကို မတပ်ခင်လှန်ကိုင်ထားစဉ်ကမှတ်မိလျှင် world တစ်ခုလုံး စောင်းသည်။ ယခု neutral တွင် position နှင့် yaw သာသုံးသည် (`gz::math::Quaterniond(0, 0, yaw)`)။ `XRControllerRendererTest` တွင် 180 degree roll လုပ်ထားသော head ဖြင့် recenter လုပ်လည်း world up မပြောင်းကြောင်း စစ်ထားသည်။ ပြင်ပြီးနောက် user က upright ဖြစ်ကြောင်းအတည်ပြုသည်။
- Eye image dump (`GZ_OPENXR_DUMP_DIR=/tmp/x` ဖြင့် frame 300 ၏ left/right eye ကို PPM သိမ်းသည်) ကိုကြည့်ရာ Gazebo ဘက်က render သည် upright၊ stereo disparity ပါ၊ controller နှင့် ray ပါသောကြောင့် 2D flat နှင့် ပြတ်ပေါ်ပြဿနာသည် Gazebo render ထဲမဟုတ်ပါ။ Layer submission (pose, fov, eye order) လည်း မှန်သည်။
- Frame rate: `appHz` 43–60 Hz (Step 11 နှင့် Step 13 တို့တွင်လည်း အတူတူ)။ `GZ_OPENXR_REFRESH_HZ=72` ဖြင့် display rate ချကြည့်ရာ မပြောင်းလဲပါ (`XRRuntime` တွင် env ထည့်ထားသည်၊ default 90 Hz၊ runtime ၏ rate စာရင်း log ထုတ်သည်)။ blit တွင် `glFinish` သုံးကြည့်ရာ အနည်းငယ်သာ တည်ငြိမ်လာသဖြင့် မထားဘဲ ပြန်ဖယ်ထားသည်။ vertical flip ပိတ်ကြည့်ရာ အကျိုးမရှိ။
- Step 11 build ကိုပင် ယခုပတ်ဝန်းကျင်တွင် run ကြည့်ရာ 2D flat နှင့် ပြတ်ပေါ် အတူတူဖြစ်သည်။ ဆိုလိုသည်မှာ code အပြောင်းအလဲမဟုတ်ဘဲ ပတ်ဝန်းကျင် (system reboot 18:45 ပြီးနောက် NVIDIA driver 580.196.11၊ WiVRn flatpak runtime ထပ်ထည့်ခြင်း၊ Quest 3S ကို USB 2.0 (480 Mbps) ဖြင့် adb tether `wivrn+tcp://127.0.0.1:9757` သို့ dashboard က auto ချိတ်ခြင်း) ကြောင့်ဖြစ်နိုင်သည်။ USB ဖြုတ်ပြီး Wi-Fi (5 GHz) ဖြင့်ချိတ်သောအခါ ပြတ်ပေါ်နှင့် 2D flat ပြေလည်ကြောင်း user က အတည်ပြုသည် (WiVRn dashboard တွင် `Running` ကိုဖွင့်မှ Quest app မှာ PC server ပေါ်သည်)။
- ကျန်ပြဿနာ: ခေါင်းလှည့်လျှင် အနားတွင် အမည်းစွန်းမြင်ရခြင်းကို FOV tangent 15% overscan (`GZ_OPENXR_FOV_OVERSCAN`) ဖြင့်လျှော့ထားသည်။ `appHz` သည် 60 Hz ဝန်းကျင်သာဖြစ်ပြီး (Gazebo GUI render event ကြောင့်) VR loop ခွဲထုတ်ခြင်းကို မလုပ်ရသေးပါ။
- ကန့်သတ်ချက်: Controller ray သည် 2 m အသေဖြစ်ပြီး object နှင့် မထိစစ်သေးပါ (Step 41)။ Grip button input မထည့်ရသေးပါ (Step 42)။ Head tracking မရသေးသည့်အချိန်တွင် `Waiting for validated stereo camera textures` log ထပ်ခါထပ်ခါပေါ်သည်မှာ Step 13 မှ ရှိပြီးသားဖြစ်သည်။

## $\color{red}{\text{Step 41 Object Selection}}$

Project: `openxr_ws/gz-harmonic/gazebo_openxr_step41_Object_Selection/`။ Step 40 ကို ကူးယူပြီးဆက်လုပ်ထားပြီး Step 40 မူရင်းကို မပြင်ပါ။ အသေးစိတ်: [readme/gz-harmonic/41_ObjectSelection.md](./readme/gz-harmonic/41_ObjectSelection.md)။

- `XRInteractionManager`: controller ၏ aim ray ကို `gz::rendering::RayQuery` ဖြင့် GUI scene ထဲပစ်ပြီး ထိသော visual ကို root ၏ child (model visual) အထိတက်ကာ hover object အဖြစ်ယူသည်။ `ground_plane` နှင့် `xr_` visual များကို မထည့်ပါ။ Controller ၏ ကိုယ်ပိုင် ray က query ကိုမပိတ်စေရန် query မတိုင်မီ `XRControllerRenderer::HideAll()` ခေါ်သည်။
- `XRSelectionLogic`: trigger 0.6 နှင့်အထက်တွင်နှိပ် (hysteresis 0.3) ၊ hover object ကိုနှိပ်လျှင် select၊ ထပ်နှိပ်လျှင် deselect၊ အလွတ်နေရာနှိပ်လျှင် ရှင်းသည်။ Tracking ပျောက်လျှင် hover ပျောက်ပြီး selection မပျောက်ပါ။
- Highlight: hover = အဝါ wireframe box၊ selected = အစိမ်း wireframe box။ Ray သည် ထိသည့်နေရာတွင် တိုပြီး မထိလျှင် 2 m။
- Test: `XRSelectionLogicTest` (logic) နှင့် `XRInteractionManagerTest` (OGRE2 ray query၊ nested link visual၊ ground plane ကိုကျော်ခြင်း၊ select/clear) ထည့်ပြီး ctest 9/9 pass။
- Live (Quest + WiVRn Wi-Fi): `box` ကိုညွှန်လျှင် ray တိုပြီး အဝါ wireframe ပေါ်ကြောင်း၊ trigger နှိပ်လျှင် အစိမ်းပြောင်းကြောင်း user က အတည်ပြုသည်။ Log: `[XRSelect] right selected: box`။
- ကန့်သတ်ချက်: Actor (skinned mesh) များကို hover လုပ်သည်ကို log တွင်မတွေ့ပါ။ Object ကို မရွှေ့နိုင်သေးပါ (Step 42)၊ grip button input မရှိသေးပါ။

## $\color{red}{\text{Step 42 Grab Move Release}}$

Project: `openxr_ws/gz-harmonic/gazebo_openxr_step42_Grab_Move/`။ Step 41 ကို ကူးယူပြီးဆက်လုပ်ထားပြီး Step 41 မူရင်းကို မပြင်ပါ။ အသေးစိတ်: [readme/gz-harmonic/42_GrabMoveRelease.md](./readme/gz-harmonic/42_GrabMoveRelease.md)။

- `XRInput`: `/input/squeeze/value` action (Oculus Touch နှင့် Meta Touch Plus binding နှစ်ခုလုံး) နှင့် `HandState::squeeze` ထည့်သည်။
- `XRGrabLogic`: grip 0.7 နှင့်အထက် နှိပ်၊ 0.3 နှင့်အောက် လွှတ်၊ fresh press တွင်သာ grab။ Tracking ပျောက်လျှင် grab ရပ်သည်။ (X11 ၏ `None` macro နှင့်မတိုက်ရန် enum ကို `Idle/Began/Ended` ဟုမှည့်ထားသည်။)
- `XRInteractionManager`: grab စချိန် `grip.Inverse() * objectWorldPose` ကိုသိမ်းပြီး တစ်ဖရိမ်စီ `grip * offset` ကို pose sink သို့ပို့သည်။ Target သည် hover object၊ မရှိလျှင် selected object။
- `XRWorldBridge`: `gz::transport` ဖြင့် `/world/<name>/set_pose` ကိုခေါ်သည် (world အမည်ကို service စာရင်းမှရှာ၊ request သုံးခုထက်ပိုလျှင်ကျော်)။ CMake တွင် `gz-transport13` နှင့် `gz-msgs10` ထပ်ချိတ်သည်။
- Hover ပြတ်ပေါ်ပြင်ဆင်ချက် (Step 41 မှာပါရှိသော bug): `GZ_OPENXR_SELECT_DEBUG=1` log ဖြင့် aim ray သည် object ပတ်လည် hover highlight box (`xr_select_*_hover`) ကို ပထမဆုံးထိနေသည်ကို တွေ့ရသည်။ ယခု ray သည် `xr_` visual များကို ဖြတ်ကျော်ပြီး ဆက်ပစ်သည်။ Highlight box ကို object ထက် 0.04 m ကြီးစေသည်။
- Test: `XRGrabLogicTest`, `XRWorldBridgeTest` အသစ်၊ `XRInteractionManagerTest` တွင် grab pose စစ်ချက်ထပ်ထည့်သည်။ ctest 11/11 pass။ (Highlight bug ကို OGRE2 test ထဲတွင် ပြန်မဖြစ်စေနိုင်သောကြောင့် regression test မဟုတ်ဘဲ live log ဖြင့်သာ အတည်ပြုထားသည်။)
- Live: `gz service` ဖြင့် `set_pose` က box ကိုရွှေ့ကြောင်းအတည်ပြုသည်။ Quest ပေါ်တွင် `[XRGrab] right grabbed: box` / `released` သုံးကြိမ်ပေါ်ပြီး server ရှိ box pose ပြောင်းကြောင်းတွေ့သည်။ ခံစားရပုံကို user ထံမှ မျက်စိဖြင့် အတည်ပြုရန်ကျန်သည်။
- ကန့်သတ်ချက်: Direct pose control ဖြစ်၍ grab နေစဉ် physics နှင့်ပွတ်တိုက်နိုင်ပြီး release တွင် velocity မသုညပြုပါ။ Actor ကို ray ဖြင့်မထိသေးပါ။

## $\color{red}{\text{Step 43 Thumbstick Haptics Simulation Commands}}$

Project: `openxr_ws/gz-harmonic/gazebo_openxr_step43_Thumbstick_Haptics/`။ Step 42 ကို ကူးယူပြီးဆက်လုပ်ထားပြီး Step 42 မူရင်းကို မပြင်ပါ။ အသေးစိတ်: [readme/gz-harmonic/43_ThumbstickHaptics.md](./readme/gz-harmonic/43_ThumbstickHaptics.md)။

- `XRInput`: thumbstick (vector2f)၊ thumbstick click (boolean) နှင့် haptic output action များထည့်ပြီး `Vibrate()` ဖြင့် `xrApplyHapticFeedback` ကိုခေါ်သည်။
- `XRLocomotion`: ဘယ်လက် stick ဖြင့် ခေါင်းကြည့်ရာဘက်သို့ ရွှေ့ (2 m/s)၊ ညာလက် stick ဖြင့် ခေါင်းတည်နေရာတွင် လှည့် (90 degree/s)။ Deadzone 0.15၊ frame gap 0.1 s ကန့်သတ်။ Gazebo world anchor ကိုရွှေ့သဖြင့် မျက်လုံး၊ controller နှင့် grab လုပ်ထားသော object အတူလိုက်သည်။ Session ရပ်လျှင် anchor ကို `(0, 0, 2)` သို့ပြန်ထားသည်။
- Simulation command: ညာ stick click တစ်ကြိမ်လျှင် `XRWorldBridge::TogglePause()` ဖြင့် `/world/<name>/control` ကို `pause` ဖြင့်ခေါ်သည် (`/world/<name>/stats` မှ လက်ရှိ paused ကိုသိ)။ `actor.sdf` သည် စတင်ချိန်တွင် paused ဖြစ်သည်။
- Haptics: hover 0.15၊ select 0.5 (ရှင်းလျှင် 0.25)၊ grab 0.9၊ release 0.3။
- Test: `XRLocomotionTest` အသစ်၊ `XRWorldBridgeTest` တွင် pause toggle၊ `XRInteractionManagerTest` တွင် haptic cue စစ်ချက်ထပ်ထည့်၊ fake OpenXR runtime တွင် မလိုသော API ၃ ခုထည့်သည်။ ctest 12/12 pass။
- Live (Quest + WiVRn Wi-Fi): `[XRSim] play requested` ပေါ်ပြီး box ကျ၊ `[XRMove]` log တွင် anchor `x≈2.1` နှင့် yaw ပြောင်း၊ `[XRInput] haptic` log (0.15၊ 0.9၊ 0.3) ပေါ်ကာ user က ရွှေ့/လှည့်ရပြီး controller တုန်ကြောင်း အတည်ပြုသည်။
- ကန့်သတ်ချက်: Locomotion သည် z မပြောင်းပြီး ground collision မစစ်ပါ။ Snap turn နှင့် comfort vignette မပါ။ World တွင် robot မရှိသေးသောကြောင့် robot command (`cmd_vel`) မထည့်ရသေးပါ။

### $\color{cyan}{\text{Frame rate 60 Hz မှ 90 Hz သို့ (Step 43 တွင်ပြင်)}}$

- User တွေ့ရှိချက်: VR တွင် ခေါင်းလှည့်လျှင် delay ရှိပြီး ပုံမကြည်ပါ။ Step 11 ကို Wi-Fi ဖြင့်ပြန်စမ်းရာလည်း Step 43 နှင့်အတူတူဖြစ်သောကြောင့် Step 40–43 code ကြောင့်မဟုတ်ပါ။
- အကြောင်းရင်း: `appHz` သည် Step 11 မှ 43 အားလုံးတွင် 60 Hz သာရှိပြီး headset display က 90 Hz တောင်းထားသည်။ VR loop ကို Gazebo GUI ၏ render event ဖြင့်မောင်းထားပြီး GUI window ၏ vsync (monitor HDMI 60 Hz) က ထိန်းထားသည်။ `LD_PRELOAD` shim ဖြင့် `glXSwapIntervalEXT` ကို 0 ဖိအတင်းထားကြည့်ရာ `appHz` 90.0 ရသည်ကို အတည်ပြုသည်။ (`__GL_SYNC_TO_VBLANK=0`၊ `QSG_RENDER_LOOP=basic`၊ 72 Hz ချခြင်း၊ `glFinish` တို့က မထူးခဲ့ပါ။)
- ပြင်ဆင်ချက်: `XRRuntime::DisableVsync()` သည် frame တိုင်း GUI window ၏ X window (`MainWindow::QuickWindow()->winId()`) ကို `glXSwapIntervalEXT(dpy, window, 0)` ဖြင့် vsync ပိတ်သည်။ Render event ၏ လက်ရှိ drawable သည် offscreen surface ဖြစ်သောကြောင့် အဲဒီ drawable ကို ပိတ်ရာ အကျိုးမရှိခဲ့ပါ (window id ကို plugin က `SetWindowDrawable` ဖြင့်ပေးရသည်)။ `xrWaitFrame` က headset နှင့်ညှိပေးသဖြင့် loop မလွန်ပါ။ `GZ_OPENXR_VSYNC=1` ဖြင့် မူလအတိုင်းပြန်ထားနိုင်သည်။
- ရလဒ်: `appHz` 89.9၊ `predictedHz` 90၊ camera CPU 3.1 ms၊ Begin total 7–8 ms (90 Hz budget 11.1 ms အတွင်း)။ ctest 12/12 pass (fake runtime တွင် `glXGetProcAddressARB` mock ထည့်)။
- ကျန်ခြင်း: ပြင်ပြီး Quest ထဲမှ smooth/ကြည်လင်မှုကို user ထံမှ မအတည်ပြုရသေးပါ။ ကြည်လင်မှုအတွက် WiVRn dashboard Settings (bitrate၊ codec၊ resolution scale) ကို မစစ်ရသေးပါ။ Eye texture နှင့် swapchain သည် runtime အကြံပြု 2198 x 2302 အတိုင်းဖြစ်ပြီးသားဖြစ်သည်။
- User အတည်ပြုချက်: USB ဖြင့်ချိတ်လျှင် smooth ဖြစ်ပြီး အမည်းစွန်းမရှိတော့ပါ (Wi-Fi ဖြင့်ချိတ်လျှင် delay ကျန်သည်)။ ထိုအခါ ကျန်ပြဿနာမှာ အလွန်ဝေးသော object များ ပုံမကြည်ဘဲ တုန်ခါခြင်း (shimmer) ဖြစ်သည်။
- Shimmer ပြင်ဆင်ချက်: Eye camera နှစ်ခုတွင် MSAA 4x (`SetAntiAliasing(4)`) ထည့်သည်။ `GZ_OPENXR_MSAA=0` ဖြင့်ပိတ်၊ 2/8 စသည်ဖြင့်ပြောင်းနိုင်သည်။ ဝေးသွားသော ပါးလွှာသော မျဉ်းများ (Gazebo grid ကဲ့သို့) တွင် gray level 2 မှ 5 သို့ တိုးကာ အစွန်းချောမွေ့လာကြောင်း offscreen စမ်းသပ်မှုဖြင့် အတည်ပြုသည်။ MSAA ဖွင့်ထားစဉ် `appHz` 90 နှင့် camera CPU 3.7 ms ဖြစ်သည်။ ctest 12/12 pass။
- မှတ်ချက်: 3.7 ms သည် CPU အချိန်သာဖြစ်ပြီး GPU အချိန်ကို မတိုင်းရသေးပါ။ ဆက်မကြည်လျှင် WiVRn dashboard Settings (bitrate၊ codec၊ resolution scale) ကိုစစ်ရန်နှင့် eye texture ကို runtime ထက်ကြီးကြီး render ပြီး downsample (supersampling) လုပ်ရန် ကျန်သည်။
- User အတည်ပြုချက်: MSAA 4x ထည့်ပြီးနောက် ပိုကြည်လင်လာပြီး အဆင်ပြေသည်။
- ပိုကြည်လင်အောင် ထပ်စမ်းချက်: `GZ_OPENXR_RENDER_SCALE` (default 1) ဖြင့် swapchain နှင့် eye render size ကို runtime အကြံပြုချက်ထက်ကြီးစေနိုင်သည် (runtime maximum 4396 x 4604 အထိ)။ RTX 3060 တွင် 1.15 ဖြင့်စမ်းရာ Begin total သည် 8 ms မှ 11.5 ms (90 Hz budget 11.1 ms) သို့တက်ကာ `appHz` 60 သို့ပြန်ကျသောကြောင့် default ကို 1 ထားသည်။ ထို့ကြောင့် Gazebo ဘက်တွင် ဒီထက်ပိုကြည်လင်ရန် GPU အားမကျန်တော့ပါ (MSAA 4x နှင့် overscan 15% ပါပြီးသား)။ ကျန်သော ရွေးချယ်စရာမှာ Quest ထဲက WiVRn app setting (resolution scale၊ bitrate၊ codec) နှင့် MSAA/overscan နှစ်ခုကို ချိန်ခြင်းဖြစ်သည်။ WiVRn dashboard (PC) ၏ Settings တွင် Encoder (Auto) သာ ရှိပြီး bitrate နှင့် resolution မရှိပါ။
- Test: fake runtime test သည် `GZ_OPENXR_RENDER_SCALE=2` ကိုသတ်မှတ်ပြီး swapchain အရွယ်အစားကို 2 ဆ ဖြစ်ကြောင်းစစ်သည်။ ctest 12/12 pass။
- မှတ်ချက်: WiVRn server session ပြတ်လျှင် `~/.config/openxr/1/active_runtime.json` ပျောက်ပြီး Gazebo သည် `Extension enumeration failed: -51` ပေးသည်။ Quest ထဲက WiVRn app ကို ပြန်ချိတ်ရန်လို သည်။


## $\color{red}{\text{Step 44 VR Dashboard}}$

Project: `openxr_ws/gz-harmonic/gazebo_openxr_step44_VR_Dashboard/`။ Step 43 ကို ကူးယူပြီးဆက်လုပ်ထားပြီး Step 43 မူရင်းကို မပြင်ပါ။ အသေးစိတ်: [readme/gz-harmonic/44_VRDashboard.md](./readme/gz-harmonic/44_VRDashboard.md)။

- VR ထဲတွင် dashboard ကို OpenXR quad composition layer အဖြစ်ပြသည်။ Robot position၊ velocity၊ joint angle၊ motor temperature၊ battery၊ collision နှင့် CPU/GPU၊ FPS/frame time၊ network latency ပါသည်။
- Robot မရှိသေးသောကြောင့် robot data နှင့် network latency သည် sample (invented) ဖြစ်ပြီး dashboard ပေါ်တွင် `SAMPLE DATA` ဟုပြသည်။ CPU (`/proc/stat`)၊ GPU (NVML)၊ FPS/frame time (`XRRuntime`) သာ အစစ်။
- Class: `Telemetry.hh` (data struct)၊ `RobotTelemetrySource` (`Sample...` နှင့် အလွတ် `Gazebo...` skeleton)၊ `SystemMonitor`၊ `NetworkLatencyProbe`၊ `DashboardRenderer` (QPainter)၊ `XRDashboard` (worker thread၊ 4 Hz)၊ `XRQuadLayer`။ `GZ_OPENXR_DASHBOARD_SOURCE=gazebo` ဖြင့် robot source ပြောင်းနိုင်သည်။
- ဘယ်လက် thumbstick click ဖြင့် Wrist၊ HUD၊ Off ပြောင်းသည်။
- Quest screenshot တွင် dashboard ပေါ်ကြောင်းတွေ့ရသော်လည်း အပေါ်အောက်ပြောင်းပြန်ဖြစ်နေသဖြင့် upload တွင် အတန်းလှန်ထားသည်။ ပြင်ပြီးနောက် Quest ထဲတွင် မစစ်ရသေးပါ၊ ပုံ အနည်းငယ်ဝါးနေခြင်းကိုလည်း ဆက်စစ်ရန်ကျန်သည်။
- ctest 14/14 pass။

## $\color{red}{\text{Step 45 Quest Button Mapping}}$

Project: `openxr_ws/gz-harmonic/gazebo_openxr_step45_Button_Mapping/`။ Step 44 ကို ကူးယူပြီးဆက်လုပ်ထားပြီး Step 44 မူရင်းကို မပြင်ပါ။ အသေးစိတ်: [readme/gz-harmonic/45_ButtonMapping.md](./readme/gz-harmonic/45_ButtonMapping.md)။

- ခလုတ်များ: Right Trigger = Select၊ Left Trigger = Sprint (လျှောက်ခြင်း 2.5 ဆ)၊ Grip နှစ်ဖက် = Grab၊ A = Pause/Play၊ B = Recenter၊ X = Dashboard mode ပြောင်း၊ Y = ResetWorld။ Thumbstick နှစ်ဖက်သည် လျှောက်/လှည့်အတိုင်း။ Stick click နှစ်ခု၏ အရင်တာဝန်ကို ဖယ်ထားသည်။
- `XRInput` တွင် X/Y/A/B (`/input/x|y|a|b/click`) action ထည့်သည်။ `XRControls` (Button၊ Action၊ binding table) သည် mapping ဆုံးဖြတ်ချက်အားလုံးကို တစ်နေရာတည်းထားသည်။ `GazeboOpenXR::UpdateControls()` ၏ `switch` တစ်ခုက action တစ်ခုချင်း ဘာလုပ်သည်ကို ခေါ်သည်။ အရင် `XRCamera` ထဲရှိ stick click pause ကို ဖယ်သည်။
- `config/controls.conf` (`Pause = A` ပုံစံ၊ `None` ဖြင့်ပိတ်၊ မဖော်ပြသည်က default) ဖြင့် build မပြန်ဘဲ ပြောင်းနိုင်သည်။ `gg` က `GZ_OPENXR_CONTROLS` အဖြစ်ပေးသည်။ ပို့ပေးသောဖိုင်သည် default နှင့်တူကြောင်း test ကစစ်သည်။
- `XRWorldBridge::ResetWorld()` (`/world/<name>/control` သို့ `reset { all: true }`) ထည့်သည်။
- ctest 15/15 pass။ Live တွင် `controls.conf` load ပြီး ခလုတ်ရှစ်ခု log ပေါ်ကြောင်း အတည်ပြုသည်။ ခလုတ်များကို Quest ထဲတွင် မစမ်းရသေးပါ။
- Gazebo GUI: `config/gui.config` မှ World (component inspector) နှင့် Entity tree ကိုဖယ်ပြီး Gazebo OpenXR panel ကို docked ဖြင့် auto ပြသည်။ `~/.bash_vr` ၏ `gg` သည် `--gui-config` မပါသော alias ဟောင်းဖြစ်နေသဖြင့် `gg()` function (WiVRn မပွင့်သေးလျှင်ဖွင့်ပေး) ဖြင့် အစားထိုးသည်။ Screenshot ဖြင့် panel ပြောင်းကြောင်းအတည်ပြုသည်။

## $\color{red}{\text{Step 46 VR Object Interaction}}$

Project: `openxr_ws/gz-harmonic/gazebo_openxr_step46_VR_Interaction/`။ Step 45 ကို ကူးယူပြီးဆက်လုပ်ထားပြီး Step 45 မူရင်းကို မပြင်ပါ။ အသေးစိတ်: [readme/gz-harmonic/46_VRObjectInteraction.md](./readme/gz-harmonic/46_VRObjectInteraction.md)။ ခလုတ် mapping နှင့် `controls.conf` မပြောင်းပါ။

- Flow: ray ညွှန် (hover အဝါ) → Right Trigger ရွေး (အစိမ်း) → Grip ကိုင် (cyan) → Grip လွှတ်။ Grab သည် ရွေးထားသော object ကိုသာ၊ model တစ်ခုကို လက်တစ်ဖက်သာ ကိုင်နိုင်သည်။ Selection ကို လက်နှစ်ဖက်မျှဝေ၊ ကိုင်စဉ် မပြောင်း။
- Client ကို `XRRaycast` (`GZ_OPENXR_RAY_DISTANCE`)၊ `XRObjectGrab` + `XRObjectTransform` (grab offset)၊ `XRInteractionState` (Idle/Hovering/Selected/Grabbed/Manipulating/Releasing) ခွဲပြီး `XRInteractionManager` က ချိတ်သည်။ `XRControls` ထဲ interaction logic မထည့်ပါ။
- Physics: Step 45 ၏ `set_pose` တစ်ခုတည်းသည် gravity velocity စုပုံပြီး လက်ဦးနှုန်းမပေးနိုင်သဖြင့် server-side `VRGrabSystem` plugin ထည့်သည်။ ကိုင်စဉ် `Model::SetWorldPoseCmd` + link velocity 0၊ လွှတ်လျှင် လက်ဦးနှုန်း (အများဆုံး 4 m/s) ပေးပြီး physics ပြန်၊ hold message 0.3 s ရပ်လျှင် (tracking ပျောက်) velocity 0 ဖြင့်လွှတ်။ `/xr/grab/{hold,release,eligible}` topic သုံးသည်။ Plugin မရှိသော world တွင် `set_pose` ကိုသာသုံး။
- Highlight သည် object ၏ material မထိသော သီးသန့် AABB wireframe overlay box (hover အဝါ၊ ရွေးအစိမ်း၊ ကိုင် cyan)။ Mesh outline မဟုတ်။
- Test world `worlds/vr_interaction.sdf` (`actor.sdf` သည် dynamic object မရှိ): table၊ dynamic object ခြောက်ခု၊ target pad၊ wall (static, ရွေးမရ)။ `gg` သည် ၎င်းကို default ဖွင့်ပြီး `GZ_SIM_SYSTEM_PLUGIN_PATH` ပေး။ `~/.bash_vr` နှင့် repo ၏ bash ဖိုင်နှစ်ခုလုံး တူအောင်ပြင်။
- ctest 17/17 pass (VRGrabSystemTest headless physics၊ XRObjectGrabTest၊ XRInteractionManagerTest ချဲ့၊ XRWorldBridgeTest plugin protocol)။ Server ကို `gz topic` ဖြင့်စမ်းပြီး hold (z 1.5996 မကျ) နှင့် release (ကြမ်းပြင်သို့ကျ) အတည်ပြု။ GUI+server load log စစ်။
- **Quest ထဲတွင် မစမ်းရသေးပါ** (headset adb `unauthorized`၊ OpenXR runtime မရှိ)။ ပစ်ခြင်း velocity frame၊ contact တည်ငြိမ်မှု၊ table အမြင့်/အကွာအဝေးကို user ထံမှ အတည်ပြုရန်။ Request စာသား "The manager must:" တွင်ပြတ်သွားသဖြင့် ရှေ့ပိုင်း requirement များအတိုင်း ဆက်လုပ်ထားသည်။

