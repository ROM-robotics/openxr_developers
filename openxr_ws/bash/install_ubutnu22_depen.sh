#!/usr/bin/env bash
# Ubuntu 22.04 developer setup for openxr_developers.
# Installs what the repo needs but does not contain, then copies
# openxr_ws/bash/. bash_vr to ~/.bash_vr.
#
#   openxr_ws/bash/install_ubutnu22_depen.sh                 everything (no MuJoCo)
#   openxr_ws/bash/install_ubutnu22_depen.sh --with-mujoco   + MuJoCo SDK in /opt
#   openxr_ws/bash/install_ubutnu22_depen.sh --no-wivrn      skip flatpak WiVRn
#   openxr_ws/bash/install_ubutnu22_depen.sh --bash-vr-only  only copy ~/.bash_vr
#
# Every step can be re-run safely. Needs sudo and an internet connection.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
MUJOCO_VERSION="${MUJOCO_VERSION:-4.0.1}"

WITH_MUJOCO=0
WITH_WIVRN=1
BASH_VR_ONLY=0
for arg in "$@"; do
    case "$arg" in
        --with-mujoco) WITH_MUJOCO=1 ;;
        --no-wivrn) WITH_WIVRN=0 ;;
        --bash-vr-only) BASH_VR_ONLY=1 ;;
        -h|--help) sed -n '2,12p' "$0"; exit 0 ;;
        *) echo "Unknown option: $arg (see --help)" >&2; exit 1 ;;
    esac
done

step() { echo; echo "=== $* ==="; }
apt_install() { sudo apt-get install -y --no-install-recommends "$@"; }

# Copies ". bash_vr" to ~/.bash_vr with this checkout's path, keeping a
# backup of a different existing file.
install_bash_vr() {
    step ". bash_vr -> $HOME/.bash_vr"
    local src="$SCRIPT_DIR/. bash_vr"
    local dst="$HOME/.bash_vr"
    local tmp
    tmp="$(mktemp)"
    sed "s#/home/mr_robot/Desktop/Git/openxr_developers#$REPO_ROOT#g" "$src" > "$tmp"
    if [ -f "$dst" ] && ! cmp -s "$tmp" "$dst"; then
        cp "$dst" "$dst.bak.$(date +%Y%m%d%H%M%S)"
        echo "Existing ~/.bash_vr backed up"
    fi
    install -m 0644 "$tmp" "$dst"
    rm -f "$tmp"
    echo "Copied to $dst. Load it in a VR terminal with: source ~/.bash_vr"
}

if [ "$BASH_VR_ONLY" = 1 ]; then
    install_bash_vr
    exit 0
fi

# shellcheck disable=SC1091
. /etc/os-release
if [ "${ID:-}" != "ubuntu" ] || [ "${VERSION_ID:-}" != "22.04" ]; then
    echo "Warning: written for Ubuntu 22.04, this is ${PRETTY_NAME:-unknown}" >&2
fi

# 1. Build tools ------------------------------------------------------------
step "Build tools"
sudo apt-get update
apt_install build-essential cmake ninja-build pkg-config git curl wget \
    gnupg lsb-release ca-certificates python3 shellcheck

# 2. Gazebo Harmonic (OSRF apt repository) ------------------------------------
step "Gazebo Harmonic"
if [ ! -f /etc/apt/sources.list.d/gazebo-stable.list ]; then
    sudo curl -fsSL https://packages.osrfoundation.org/gazebo.gpg \
        -o /usr/share/keyrings/pkgs-osrf-archive-keyring.gpg
    echo "deb [arch=$(dpkg --print-architecture) signed-by=/usr/share/keyrings/pkgs-osrf-archive-keyring.gpg] http://packages.osrfoundation.org/gazebo/ubuntu-stable $(lsb_release -cs) main" \
        | sudo tee /etc/apt/sources.list.d/gazebo-stable.list > /dev/null
    sudo apt-get update
fi
apt_install gz-harmonic

# 3. Libraries for the plugins, tests and MuJoCo viewers --------------------
step "OpenGL / X11 / Vulkan / Qt5 / yaml-cpp / GLFW"
apt_install \
    libx11-dev libgl-dev libglx-dev libopengl-dev libegl-dev \
    libgl1-mesa-dev libglu1-mesa-dev mesa-common-dev \
    libxxf86vm-dev libxrandr-dev libxcb-glx0-dev \
    libvulkan-dev vulkan-tools mesa-utils \
    qtbase5-dev qtdeclarative5-dev qtquickcontrols2-5-dev \
    qml-module-qtquick2 qml-module-qtquick-controls2 qml-module-qtquick-layouts \
    qml-module-qtquick-window2 qml-module-qtquick-templates2 \
    qml-module-qt-labs-folderlistmodel qml-module-qt-labs-settings \
    qml-module-qtquick-dialogs \
    libyaml-cpp-dev libglfw3-dev

# 4. OpenXR loader, built from the SDK copy in this repo ----------------------
step "OpenXR SDK (openxr_sdk_source -> /usr/local)"
if [ -f /usr/local/lib/cmake/openxr/OpenXRConfig.cmake ]; then
    echo "Already installed in /usr/local"
else
    cmake -S "$REPO_ROOT/openxr_sdk_source" -B "$REPO_ROOT/openxr_sdk_source/build" \
        -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr/local \
        -DBUILD_TESTS=OFF -DBUILD_API_LAYERS=OFF -DBUILD_CONFORMANCE_TESTS=OFF
    cmake --build "$REPO_ROOT/openxr_sdk_source/build" -j"$(nproc)"
    sudo cmake --install "$REPO_ROOT/openxr_sdk_source/build"
    sudo ldconfig
fi

# 5. WiVRn OpenXR runtime (flatpak) and Meta Quest over USB -------------------
if [ "$WITH_WIVRN" = 1 ]; then
    step "WiVRn (flatpak) + adb"
    apt_install flatpak adb avahi-daemon
    sudo usermod -aG plugdev "$USER"
    flatpak remote-add --if-not-exists flathub \
        https://flathub.org/repo/flathub.flatpakrepo
    flatpak install -y flathub io.github.wivrn.wivrn

    # WiVRn falls back to software rendering (MesaLlvmpipe, OpenGL error
    # 0x505 in Gazebo) unless the flatpak GL runtime matches the kernel driver.
    if [ -r /proc/driver/nvidia/version ]; then
        driver="$(grep -oP 'Kernel Module\s+\K[0-9.]+' /proc/driver/nvidia/version)"
        flatpak install -y flathub "org.freedesktop.Platform.GL.nvidia-${driver//./-}" \
            || echo "Warning: no flatpak GL runtime for NVIDIA $driver yet" >&2
    fi

    # The manifest is linked, not copied: its library_path is relative to
    # the flatpak tree, and "active" follows flatpak updates.
    wivrn_dir="$(dirname "$(flatpak info --show-location io.github.wivrn.wivrn)")/active/files"
    mkdir -p "$HOME/.config/openxr/1"
    ln -sfn "$wivrn_dir/share/openxr/1/openxr_wivrn.json" \
        "$HOME/.config/openxr/1/active_runtime.json"
    echo "Active OpenXR runtime: $(readlink -f "$HOME/.config/openxr/1/active_runtime.json")"
fi

# 6. MuJoCo SDK (openxr_ws/mujoco) --------------------------------------------
if [ "$WITH_MUJOCO" = 1 ]; then
    step "MuJoCo $MUJOCO_VERSION -> /opt/mujoco-$MUJOCO_VERSION"
    if [ -d "/opt/mujoco-$MUJOCO_VERSION" ]; then
        echo "Already installed"
    else
        tmp="$(mktemp -d)"
        curl -fL "https://github.com/google-deepmind/mujoco/releases/download/$MUJOCO_VERSION/mujoco-$MUJOCO_VERSION-linux-x86_64.tar.gz" \
            -o "$tmp/mujoco.tar.gz"
        sudo tar -xzf "$tmp/mujoco.tar.gz" -C /opt
        rm -rf "$tmp"
    fi
    echo "Build MuJoCo projects with: export mujoco_DIR=/opt/mujoco-$MUJOCO_VERSION/lib/cmake/mujoco"
fi

# 7. Shell helpers -------------------------------------------------------------
install_bash_vr

# 8. Check ----------------------------------------------------------------------
step "Check (VRRobotics doctor)"
"$REPO_ROOT/openxr_ws/VRRobotics/tools/doctor.sh" || true

echo
echo "Done. Log out and in once so the plugdev group applies (Quest adb)."
