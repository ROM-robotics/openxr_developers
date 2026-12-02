-   romrobotics/openxr_developers:gz_harmonic_step46_vr_interaction_test image တည်ဆောက်ရန်
-   ubuntu 22.04,gazebo harmonics,metaQuest3s အသုံးပြုမည်။
- [Dockerfile.dockerignore](./Dockerfile.dockerignore) မှာ `openxr_sdk_source/specification` ကို မဖယ်ပါနှင့်။ OpenXR version ဖတ်ရန် `registry/xr.xml` နှင့် headers ထုတ်ရန် `scripts/` လိုအပ်သည်။ ဤ source များသည် build stage မှာသာ ပါပြီး final image ထဲ မပါပါ။
- [Dockerfile](./Dockerfile) တွင် `git clone` (`GnuTLS` handshake error) နှင့် ပိတ်ဆို့နေတတ်သော Launchpad PPA အစား retry ပါသည့် `curl` (`OpenSSL`) archive download များ၊ `apt.llvm.org` မှ `clang-19` (`libc++`)၊ `libxcb-glx0-dev`၊ `libopengl-dev` နှင့် `bsdextrautils` တို့ကို အသုံးပြုထားသည်။
-   gz_harmonic/gazebo_openxr_step46_VR_Interaction/README.md ထဲက 
```bash
# change world name
MY_PROJECT=gazebo_openxr_step46_VR_Interaction
MY_WORLD=vr_interaction.sdf

cd /home/mr_robot/Desktop/Git/openxr_developers
source ~/.bash_vr


# WiVRn dashboard စတင်ရန် (မဖွင့်ရသေးလျှင်)
pgrep -f wivrn-dashboard >/dev/null || { flatpak run --unset-env=LD_PRELOAD io.github.wivrn.wivrn >/dev/null 2>&1 & sleep 5; }


# GUI - Gazebo VR run (button mapping ကို config/controls.conf မှာ ပြင်ပါ၊ rebuild မလို)
CURRENT_DIR=openxr_ws/gz-harmonic/$MY_PROJECT; 
GZ_OPENXR_CONTROLS="$CURRENT_DIR/config/controls.conf" 
GZ_GUI_PLUGIN_PATH="$CURRENT_DIR/build" 
GZ_SIM_SYSTEM_PLUGIN_PATH="$CURRENT_DIR/build${GZ_SIM_SYSTEM_PLUGIN_PATH:+:$GZ_SIM_SYSTEM_PLUGIN_PATH}"

gz sim --force-version 8 -v 4 --gui-config "$CURRENT_DIR/config/gui.config" "$CURRENT_DIR/worlds/$MY_WORLD"

unset CURRENT_DIR
unset GZ_OPENXR_CONTROLS
unset GZ_GUI_PLUGIN_PATH
```
 အတိုင်း docker image run တာနဲ့ auto run ရမည်။

- ဆိုတော့ မင်းအနေနဲ့ mr_robot user, Desktop dir, Git dir, openxr_developers dir များ ဖန်တီးပြီး source code မပါ binary များကို copy ကူး သို့မဟုတ် compile လုပ်ထည့်ရမည်။
- လိုအပ်သော dependencies များ submodule များလည်း စစ်ဆေးထည့်သွင်းပါ။

- အာလုံးပြီရင် run_image.sh ဖြင့် meta quest ကို mount or link လုပ်ပြီး container အနေနဲ့ အသုံးပြုမည်။

- အခု Dockerfile စရေးပါ။