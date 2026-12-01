# $\color{#00c853}{\text{MuJoCo OpenXR Setup}}$

`openxr_ws/mujoco/` ရှိ project အားလုံးအတွက် လိုအပ်သော MuJoCo၊ GLFW၊ OpenGL၊ X11 နှင့် OpenXR dependency များကို ဤစာရွက်တွင် ဖော်ပြထားသည်။ OpenXR runtime (WiVRn) setup နှင့် OpenXR SDK စမ်းသပ်မှုသည် [gz-harmonic/00_openxr_setup.md](./00_openxr_setup.md) တွင် ရေးထားပြီးဖြစ်သောကြောင့် ဤနေရာတွင် မထပ်ရေးပါ။ ဤစာရွက်သည် MuJoCo-ဘက်မှ dependency များကိုသာ ထပ်ဆောင်းဖော်ပြသည်။

## $\color{red}{\text{၁။ MuJoCo တပ်ဆင်ခြင်း}}$

Repository root ၏ [openxr_ws/mujoco/README.md](../../openxr_ws/mujoco/README.md) အရ MuJoCo 4.0.0 သို့မဟုတ် 4.0.1 ကို သုံးရန် သတ်မှတ်ထားသည်။ MuJoCo ကို [official release](https://github.com/google-deepmind/mujoco/releases) tarball မှ install လုပ်ပြီး CMake ကနေ `find_package(mujoco)` ဖြင့် ရှာနိုင်အောင် path ကို သတ်မှတ်ပါ။

```bash
# MuJoCo tarball ကို ဒေါင်းလုတ်ပြီး /opt/mujoco-4.0.1 သို့ extract လုပ်ကြောင့် ယူဆသည်
export mujoco_DIR=/opt/mujoco-4.0.1/lib/cmake/mujoco

pkg-config --modversion mujoco 2>/dev/null || echo "pkg-config ထက် CMAKE_PREFIX_PATH/mujoco_DIR ကို သုံးပါ"
```

Session ဤ repository ကို စမ်းသပ်ချိန် MuJoCo 4.0 SDK tarball မရှိခဲ့သောကြောင့် `pip install mujoco` မှ ရရှိသော Python wheel ၏ bundled headers/`libmujoco.so` (version 3.17.0) ကို CMake မလိုအပ်ဘဲ တိုက်ရိုက် `-I`/`-L` ဖြင့် compile/link/run စမ်းသပ်ခဲ့သည်။ Public C API (`mj_*`, `mjv_*`, `mjr_*`) သည် version များကြား တည်ငြိမ်သောကြောင့် 4.0.0/4.0.1 အတွက်လည်း သက်ဆိုင်သည်ဟု မျှော်လင့်ရသော်လည်း သင့် SDK version နှင့် ပြန်စစ်ပါ။

## $\color{red}{\text{၂။ GLFW၊ OpenGL၊ X11 dependency}}$

Gazebo gz-gui Qt plugin framework မရှိသော်လည်း MuJoCo project များသည် [simulate](https://mujoco.readthedocs.io/en/stable/programming/samples.html#sausimulate) app ကဲ့သို့ GLFW window + public `mjv`/`mjr` API ဖြင့် standalone viewer အဖြစ် ဆောက်ထားသည်။

```bash
sudo apt update
sudo apt install -y \
    libglfw3-dev \
    libgl1-mesa-dev \
    libglu1-mesa-dev \
    libx11-dev \
    libopenxr-dev \
    libopenxr-loader1
```

```bash
pkg-config --modversion openxr
glxinfo -B | head -5
```

## $\color{red}{\text{၃။ Project ဖွဲ့စည်းပုံ}}$

`openxr_ws/mujoco/` ရှိ project တစ်ခုစီသည် gz-harmonic series ၏ step တစ်ခုစီနှင့် ကိုက်ညီအောင် ရေးထားသည်။

```text
openxr_ws/mujoco/
    mujoco_openxr_step01/
        CMakeLists.txt
        include/MujocoOpenXR.hh
        include/XRRuntime.hh
        src/main.cc
        src/MujocoOpenXR.cc
        src/XRRuntime.cc
        models/shapes.xml
    mujoco_openxr_step02_rendering/
    mujoco_openxr_step03_create_swapchain/
    mujoco_openxr_step04_swapchainImageAcquire/
    mujoco_openxr_step05_texture_rendering/
    mujoco_openxr_step06_coordinated_stereo_rendering/
    mujoco_openxr_step07_openGL_texture_validation/
    mujoco_openxr_step08_texture_transfer/
    mujoco_openxr_step09_render_copy_to_openxr/
    mujoco_openxr_step10_stereo_projection_layer_submission/
    mujoco_openxr_step11_continuous_stereo_rendering/
```

`Qt`/`QML` panel အစား GLFW key callback (`C`/`S`/`X`/`T`/`Y`/`U`) က request flag များကို set ပေးပြီး main render loop ၏ `OnRender()` ကို frame တိုင်း ခေါ်သည်။ Status စာသားကို `mjr_overlay` ဖြင့် window ၏ ညာဘက်အပေါ်ထောင့်တွင် ပြသည်။

## $\color{red}{\text{Q1. Build နှင့် run ဘယ်လိုလုပ်မလဲ}}$

Project တစ်ခုစီ၏ directory ထဲမှ build လုပ်ပါ။ `mujoco_DIR` (သို့မဟုတ် `CMAKE_PREFIX_PATH`) သည် MuJoCo install path ကို ညွှန်ရမည်။

```bash
# CLI
cd openxr_ws/mujoco/mujoco_openxr_step01
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -Dmujoco_DIR=/opt/mujoco-4.0.1/lib/cmake/mujoco
cmake --build build -j8
```

```bash
# GUI
./build/MujocoOpenXR models/shapes.xml
```

Window ပွင့်လာလျှင် `C` (Check OpenXR Runtime)၊ `S` (Start VR Session)၊ `X` (Stop VR Session) ကို နှိပ်ကြည့်နိုင်သည်။ Step06 နှင့် အထက်တွင် `T` (Test Stereo Rendering) ထပ်တိုးသည်။ Step11 တွင် `Y`/`U` (Start/Stop Continuous Test) ထပ်တိုးသည်။

References:
- [openxr_ws/mujoco/README.md](../../openxr_ws/mujoco/README.md)
- [gz-harmonic/00_openxr_setup.md](./00_openxr_setup.md)
