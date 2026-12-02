How to run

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