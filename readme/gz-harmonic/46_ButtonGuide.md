# $\color{#00c853}{\text{Step 46 ခလုတ်လမ်းညွှန် (ရိုးရိုး)}}$

Project: [openxr_ws/gz-harmonic/gazebo_openxr_step46_VR_Interaction](../../openxr_ws/gz-harmonic/gazebo_openxr_step46_VR_Interaction)။
ခလုတ်ပြောင်းလိုလျှင် [config/controls.conf](../../openxr_ws/gz-harmonic/gazebo_openxr_step46_VR_Interaction/config/controls.conf) ကိုပြင်ပြီး Gazebo ပြန်စပါ။ Build ပြန်မလိုပါ။

## $\color{red}{\text{ခလုတ်တစ်ခုချင်း ဘာလုပ်လဲ}}$

| ခလုတ် | Action | လုပ်ဆောင်ချက် |
|---|---|---|
| Right Trigger | Select | Ray ညွှန်ရာ object ကိုရွေး။ Ray က အဝါ၊ ရွေးပြီးရင် box က အစိမ်း |
| Left Trigger | Sprint | ဖိထားစဉ် လျှောက်ခြင်း 2.5 ဆမြန်။ Ray အရောင် မပြောင်းပါ |
| Left / Right Grip | Grab | ရွေးထားသော object ကို ကိုင်ပြီး လက်နှင့်အတူရွှေ့ |
| A | Pause | Simulation pause / play |
| B | Recenter | လက်ရှိ ခေါင်းလှည့်ရာကို "ရှေ့" ဟုသတ်မှတ်။ World က နည်းနည်းရွေ့သလိုမြင်ရ၊ object တကယ်မရွေ့ |
| X | CycleDashboard | Dashboard ကို Wrist၊ Head-locked၊ Off အလှည့်ကျပြောင်း |
| Y | ResetWorld | Model အားလုံး မူလနေရာပြန်ထား (Simulation restart) |
| Left Thumbstick | လျှောက် | ပြောင်းလို့မရ |
| Right Thumbstick | လှည့် | ပြောင်းလို့မရ |

## $\color{red}{\text{Object ကိုင်ရွှေ့နည်း}}$

1. Ray ကို object ဆီညွှန်ပါ။ Box line ပေါ်ပြီး controller တုန်ပါမည် (hover)။
2. **Right Trigger** နှိပ်ပါ။ Box အစိမ်းရောင်ဖြစ်ပါမည် (select)။
3. **Grip** (ဘယ်/ညာ) ကို ဖိထားပြီး လက်ကိုရွှေ့ပါ။ လွှတ်လျှင် object ကို လွှတ်ပါမည်။

- Select လုပ်ထားခြင်း မရှိလျှင် Grip နှိပ်လည်း ဘာမှမဖြစ်ပါ။
- Select ကို ဘယ်/ညာ နှစ်ဖက်မျှသုံးသည်။ Select လုပ်နိုင်သည်မှာ Right Trigger တစ်ခုတည်းဖြစ်သည်။
- Object ကိုင်ထားစဉ် selection မပြောင်းပါ။

## $\color{red}{\text{ခလုတ်ပြောင်းနည်း}}$

```text
# Action = Button [, Button ...]      Action = None ဖြင့် ပိတ်
Select = LeftTrigger, RightTrigger
Sprint = LeftStick
```

- Action: `Select`၊ `Grab`၊ `Sprint`၊ `Pause`၊ `Recenter`၊ `ResetWorld`၊ `CycleDashboard`။
- Button: `LeftTrigger`၊ `RightTrigger`၊ `LeftGrip`၊ `RightGrip`၊ `X`၊ `Y`၊ `A`၊ `B`၊ `LeftStick`၊ `RightStick`။
- ဖိုင်ထဲမှာ မဖော်ပြသော action သည် default ကိုသုံးသည်။

Gazebo VR run နည်းကို [openxr_ws/gz-harmonic/gazebo_openxr_step46_VR_Interaction/README.md](../../openxr_ws/gz-harmonic/gazebo_openxr_step46_VR_Interaction/README.md) တွင်ကြည့်ပါ။
