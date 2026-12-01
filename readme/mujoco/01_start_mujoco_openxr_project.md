# $\color{#00c853}{\text{MuJoCo project စတင်ခြင်း (OpenXR Runtime Check)}}$

MuJoCo project တည်ဆောက်ခြင်း၊ OpenXR runtime check code ရေးသားခြင်းနှင့် VR session start/stop စမ်းသပ်ခြင်း။ [gz-harmonic step01](./01_start_gazebo_harmonic_project.md) ၏ `GazeboOpenXR` Qt plugin ကို Qt/QML မလိုအပ်သော GLFW + MuJoCo viewer loop ပုံစံဖြင့် ပြန်ရေးထားသည်။

Project: [openxr_ws/mujoco/mujoco_openxr_step01](../../openxr_ws/mujoco/mujoco_openxr_step01)

## $\color{red}{\text{လုပ်ဆောင်ပုံ}}$

```mermaid
flowchart TD
    Main["main() — GLFW window + mjv/mjr setup"] --> Key["KeyCallback (C/S/X)"]
    Main --> Loop["Render loop (mj_step → mjv_updateScene → mjr_render)"]
    Loop --> OnRender["MujocoOpenXR::OnRender()"]
    OnRender --> Runtime["XRRuntime class"]
    Runtime --> Init["Initialize — instance/system/graphics requirements"]
    Runtime --> Session["CreateSessionFromCurrentContext — GLX binding"]
    Runtime --> Poll["PollEvents — session state machine"]
    Runtime --> Render["RenderFrame — xrWaitFrame/xrBeginFrame/xrEndFrame"]
    Loop --> Overlay["mjr_overlay — status text"]

    classDef classNode fill:#90caf9,stroke:#1565c0,color:#102a43
    classDef methodNode fill:#a5d6a7,stroke:#2e7d32,color:#102a19
    classDef structureNode fill:#e0e0e0,stroke:#616161,color:#212121
    class Main,OnRender,Key classNode
    class Init,Session,Poll,Render methodNode
    class Loop,Overlay,Runtime structureNode
```

- GLFW window တစ်ခု ဖန်တီးပြီး [models/shapes.xml](../../openxr_ws/mujoco/mujoco_openxr_step01/models/shapes.xml) (box/sphere/cylinder + ground plane — Gazebo ၏ `shapes.sdf` ကို အတုယူထားသော MJCF scene) ကို `mj_loadXML` ဖြင့် load လုပ်သည်။
- `C`/`S`/`X` key များသည် GazeboOpenXR ၏ `CheckRuntime()`/`StartVR()`/`StopVR()` Q_INVOKABLE method များကို အစားထိုးသည်။ Key callback က atomic request flag များသာ set ပေးပြီး အလုပ်အားလုံးကို frame တိုင်း `MujocoOpenXR::OnRender()` မှသာ ကိုင်တွယ်သည် (gz-harmonic ၏ Render event filter ပုံစံတူသည်)။
- `XRRuntime` class သည် gz-harmonic ၏ class အတိုင်း OpenXR instance/system/session lifecycle ကို ထိန်းချုပ်သည်။ Linux X11/GLX OpenGL binding (`XrGraphicsBindingOpenGLXlibKHR`) ကို `glXGetCurrentContext()`/`glXGetCurrentDisplay()` မှတစ်ဆင့် ရယူသောကြောင့် logic သည် gz-harmonic version နှင့် လုံးဝတူညီသည် — OpenXR ၏ graphics binding သည် rendering engine မဟုတ်ဘဲ OS/windowing layer အပေါ် မူတည်သောကြောင့်ဖြစ်သည်။
- ဤအဆင့်တွင် MuJoCo scene ကို headset ထဲ မပြသေးပါ။ `RenderFrame()` က composition layer မပါသော diagnostic frame များကိုသာ xrEndFrame ဖြင့်ပို့သည်။

## $\color{red}{\text{Q1. VR headset မပါဘဲ project ကို run လို့ရသလား}}$

ရပါတယ်။ Window ကို ဖွင့်ပြီး scene ကို ကြည့်ရန် VR headset မလိုပါ။ `C` ကိုမနှိပ်မချင်း OpenXR ကို အလိုအလျောက် initialize မလုပ်ပါ။ `C` (Check OpenXR Runtime) သို့မဟုတ် `S` (Start VR Session) ကိုနှိပ်မှသာ OpenXR runtime နှင့် headset/system ကို စစ်ဆေးသည်။ Runtime သို့မဟုတ် headset မရှိလျှင် status overlay တွင် error ပြမည်။

## $\color{red}{\text{Q2. Build နှင့် run ဘယ်လိုလုပ်မလဲ}}$

```bash
# CLI
cd openxr_ws/mujoco/mujoco_openxr_step01
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j8
```

```bash
# GUI
./build/MujocoOpenXR models/shapes.xml
```

Window ပွင့်လာလျှင် terminal နှင့် window overlay နှစ်ခုလုံးတွင် status ကို ကြည့်နိုင်သည်။ `C` ကိုနှိပ်ပြီး runtime/headset ချိတ်ထားခြင်း မရှိလျှင် terminal တွင် `xrCreateInstance failed` ကဲ့သို့ error ကို graceful ဖြစ်စွာ ပြမည် (crash မဖြစ်ပါ)။ WiVRn ကဲ့သို့ runtime ကို [00_mujoco_openxr_setup.md](./00_mujoco_openxr_setup.md) အတိုင်း ချိတ်ဆက်ပြီးမှ `S` ကိုနှိပ်ပါ။
