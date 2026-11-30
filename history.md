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
