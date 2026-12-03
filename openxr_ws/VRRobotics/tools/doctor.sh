#!/usr/bin/env bash
# VRRobotics environment doctor. Reads profiles/requirements/<os>.yaml (the
# same file the plugin's RequirementChecker reads) and checks the machine.
#
#   tools/doctor.sh            check only
#   tools/doctor.sh --build    check, then build, run ctest, print launch line
#
# Exit code: 0 all required checks passed, 1 at least one failed.

set -u
ROOT="$(cd "$(dirname "$(readlink -f "${BASH_SOURCE[0]}")")/.." && pwd)"
PROFILE_DIR="${GZ_OPENXR_PROFILE_DIR:-$ROOT/profiles}"
OS_FAMILY="$(uname -s | tr '[:upper:]' '[:lower:]')"
REQ="$PROFILE_DIR/requirements/$OS_FAMILY.yaml"
BUILD=0
[ "${1:-}" = "--build" ] && BUILD=1

if [ -t 1 ]; then G=$'\e[32m'; R=$'\e[31m'; Y=$'\e[33m'; N=$'\e[0m'; else G=; R=; Y=; N=; fi
FAILS=0
ok()   { echo "${G}[ OK ]${N} $*"; }
fail() { echo "${R}[FAIL]${N} $*"; FAILS=$((FAILS + 1)); }
warn() { echo "${Y}[WARN]${N} $*"; }

# yaml SECTION KEY: value of "KEY:" inside "SECTION:" (two-level files only).
yaml() {
    awk -v section="$1" -v key="$2" '
        /^[^ #][^:]*:/ { split($0, a, ":"); current = a[1] }
        current == section && $0 ~ "^[ ]+" key ":" {
            sub(/^[^:]*:[ ]*/, ""); sub(/[ ]*#.*/, ""); gsub(/"/, ""); print; exit
        }' "$REQ"
}
version_ge() { [ "$(printf '%s\n%s\n' "$2" "$1" | sort -V | head -n1)" = "$2" ]; }

echo "VRRobotics doctor — requirements: $REQ"
[ -f "$REQ" ] || { fail "no requirements file for '$OS_FAMILY'"; exit 1; }

# 1. OS / distro version
want_os="$(yaml os name)"; want_ver="$(yaml os min_version)"
# shellcheck disable=SC1091
. /etc/os-release 2>/dev/null || true
if [ "${ID:-}" = "$want_os" ] && version_ge "${VERSION_ID:-0}" "$want_ver"; then
    ok "OS ${PRETTY_NAME:-?} (want $want_os >= $want_ver)"
else
    fail "OS ${PRETTY_NAME:-unknown} (want $want_os >= $want_ver)"
fi

# 2. GPU driver
want_gpu="$(yaml gpu vendor)"
driver=""
if [ -r /proc/driver/nvidia/version ]; then
    driver="$(grep -oP 'Kernel Module\s+\K[0-9.]+' /proc/driver/nvidia/version)"
fi
if [ "$want_gpu" = "nvidia" ]; then
    if [ -n "$driver" ]; then ok "NVIDIA driver $driver"; else fail "NVIDIA driver not loaded"; fi
else
    ok "GPU vendor requirement: ${want_gpu:-none}"
fi

# 3. OpenXR loader
if ldconfig -p 2>/dev/null | grep -q libopenxr_loader || ls /usr/local/lib/libopenxr_loader.so* >/dev/null 2>&1; then
    ok "OpenXR loader found (want >= $(yaml openxr loader_min_version))"
else
    fail "OpenXR loader (libopenxr_loader.so) not found"
fi

# 4. Active runtime
want_rt="$(yaml openxr runtime)"
manifest="${XR_RUNTIME_JSON:-}"
for c in "${XDG_CONFIG_HOME:-$HOME/.config}/openxr/1/active_runtime.json" /etc/xdg/openxr/1/active_runtime.json; do
    [ -z "$manifest" ] && [ -f "$c" ] && manifest="$c"
done
if [ -n "$manifest" ] && grep -qi "$want_rt" "$manifest" 2>/dev/null; then
    ok "Active runtime $manifest ($want_rt)"
else
    fail "Active OpenXR runtime is not $want_rt (${manifest:-none configured})"
fi

# 5. WiVRn server
if [ "$want_rt" = "wivrn" ]; then
    if pgrep -f wivrn-server >/dev/null 2>&1; then ok "wivrn-server running"
    else warn "wivrn-server not running (start the WiVRn dashboard before Start VR)"; fi
fi

# 6. WiVRn flatpak GL runtime must match the kernel driver, otherwise WiVRn
#    falls back to MesaLlvmpipe and the plugin logs OpenGL error 0x505.
if [ "$(yaml gpu check_flatpak_gl_matches_driver)" = "true" ] && [ -n "$driver" ]; then
    want_gl="org.freedesktop.Platform.GL.nvidia-${driver//./-}"
    if ! command -v flatpak >/dev/null; then
        warn "flatpak not installed; GL runtime check skipped"
    elif flatpak list --runtime --columns=application 2>/dev/null | grep -qx "$want_gl"; then
        ok "Flatpak GL runtime $want_gl matches the driver"
    else
        have="$(flatpak list --runtime --columns=application 2>/dev/null | grep 'GL.nvidia-' | tr '\n' ' ')"
        fail "Flatpak GL runtime $want_gl missing (installed: ${have:-none}); run: flatpak install flathub $want_gl"
    fi
fi

# 7. Source checkout: build dependencies. Installed package: runtime only.
want_gz="$(yaml simulator gz_sim)"
if [ -f "$ROOT/CMakeLists.txt" ]; then
    for pkg in "gz-sim$want_gz" gz-gui8 gz-rendering8 gz-transport13 gz-math7; do
        if pkg-config --exists "$pkg" 2>/dev/null; then ok "$pkg $(pkg-config --modversion "$pkg")"
        else fail "$pkg not found (pkg-config)"; fi
    done
    if pkg-config --exists Qt5Quick 2>/dev/null; then ok "Qt5 $(pkg-config --modversion Qt5Core)"
    else fail "Qt5 Quick not found"; fi
    if pkg-config --exists yaml-cpp 2>/dev/null; then ok "yaml-cpp $(pkg-config --modversion yaml-cpp)"
    else fail "yaml-cpp not found (apt install libyaml-cpp-dev)"; fi
    if command -v cmake >/dev/null; then ok "$(cmake --version | head -n1)"
    else fail "cmake not found"; fi
else
    if gz sim --force-version "$want_gz" --versions >/dev/null 2>&1; then
        ok "gz sim $(gz sim --force-version "$want_gz" --versions 2>/dev/null | head -n1)"
    else fail "gz sim $want_gz not runnable"; fi
    for lib in "$ROOT"/lib/libGazeboOpenXR.so "$ROOT"/lib/libVRGrab.so; do
        if [ -f "$lib" ] && ! ldd "$lib" | grep -q "not found"; then ok "$(basename "$lib") libraries resolve"
        else fail "$(basename "$lib") missing or has unresolved libraries (ldd)"; fi
    done
fi

echo
if [ "$FAILS" -gt 0 ]; then
    echo "${R}$FAILS check(s) failed.${N}"
else
    echo "${G}All required checks passed.${N}"
fi

# 8. Build -> ctest -> launch
if [ "$BUILD" = 1 ] && [ ! -f "$ROOT/CMakeLists.txt" ]; then
    echo "--build needs the VRRobotics source tree" >&2
    exit 1
fi
if [ "$BUILD" = 1 ]; then
    cmake -S "$ROOT" -B "$ROOT/build" -DCMAKE_BUILD_TYPE=Release && \
    cmake --build "$ROOT/build" -j"$(nproc)" && \
    (cd "$ROOT/build" && ctest --output-on-failure) || exit 1
    echo
    echo "Launch:"
    echo "  GZ_GUI_PLUGIN_PATH=$ROOT/build GZ_SIM_SYSTEM_PLUGIN_PATH=$ROOT/build \\"
    echo "  gz sim --force-version 8 -v 4 --gui-config $ROOT/simulators/gazebo_harmonic/config/gui.config \\"
    echo "    $ROOT/simulators/gazebo_harmonic/worlds/vr_interaction.sdf"
fi
[ "$FAILS" -eq 0 ]
