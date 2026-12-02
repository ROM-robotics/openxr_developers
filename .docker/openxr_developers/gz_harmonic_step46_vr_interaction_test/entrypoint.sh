#!/usr/bin/env bash
# Container version of the "How to run" block in
# openxr_ws/gz-harmonic/gazebo_openxr_step46_VR_Interaction/README.md
#   WIVRN_AVAHI=1|0   publish the server over mDNS so the Quest finds it on Wi-Fi (default 1)
#   WIVRN_USB=auto|0  when a Quest is on USB, adb-reverse port 9757 and launch the WiVRn client
set -eo pipefail

MY_PROJECT="${MY_PROJECT:-gazebo_openxr_step46_VR_Interaction}"
MY_WORLD="${MY_WORLD:-vr_interaction.sdf}"
WIVRN_AVAHI="${WIVRN_AVAHI:-1}"
WIVRN_USB="${WIVRN_USB:-auto}"

cd "${REPO_DIR:-/home/mr_robot/Desktop/Git/openxr_developers}"
# shellcheck disable=SC1090
source ~/.bash_vr
mkdir -p "$XDG_RUNTIME_DIR" "$XDG_CONFIG_HOME/wivrn"

# Drop-in for a custom command: docker run ... <image> bash
if [ "$#" -gt 0 ]; then exec "$@"; fi

SERVER_ARGS=(--no-manage-active-runtime)
if [ "$WIVRN_AVAHI" = "1" ] && sudo -n true 2>/dev/null; then
    sudo mkdir -p /run/dbus
    pgrep -x dbus-daemon >/dev/null || sudo dbus-daemon --system --fork
    pgrep -x avahi-daemon >/dev/null || sudo avahi-daemon --daemonize --no-drop-root --no-rlimits || true
else
    SERVER_ARGS+=(--no-publish-service)
fi

PIDS=()
cleanup() { for p in "${PIDS[@]}"; do kill "$p" 2>/dev/null || true; done; }
trap cleanup EXIT INT TERM

# WiVRn server (replaces the flatpak dashboard of the host setup)
wivrn-server "${SERVER_ARGS[@]}" &
PIDS+=($!)
sleep 3

if [ "$WIVRN_USB" != "0" ] && command -v adb >/dev/null; then
    if adb devices 2>/dev/null | awk 'NR>1 && $2=="device"' | grep -q .; then
        adb reverse tcp:9757 tcp:9757
        adb shell am start -a android.intent.action.VIEW -d "wivrn+tcp://localhost" org.meumeu.wivrn || true
    else
        echo "adb: no Quest on USB, waiting for a Wi-Fi connection" >&2
    fi
fi

# GUI - Gazebo VR run (button mapping: config/controls.conf, no rebuild needed)
CURRENT_DIR="$PWD/openxr_ws/gz-harmonic/$MY_PROJECT"
export GZ_OPENXR_CONTROLS="${GZ_OPENXR_CONTROLS:-$CURRENT_DIR/config/controls.conf}"
export GZ_GUI_PLUGIN_PATH="$CURRENT_DIR/build"
export GZ_SIM_SYSTEM_PLUGIN_PATH="$CURRENT_DIR/build${GZ_SIM_SYSTEM_PLUGIN_PATH:+:$GZ_SIM_SYSTEM_PLUGIN_PATH}"

gz sim --force-version 8 -v 4 --gui-config "$CURRENT_DIR/config/gui.config" "$CURRENT_DIR/worlds/$MY_WORLD"
