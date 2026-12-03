#!/usr/bin/env bash
# Builds a Debian package (.deb) of the VRRobotics VR plugins for
# Ubuntu 22.04 + Gazebo Harmonic (gz-sim 8), installable on other machines.
#
#   tools/build_deb.sh                       build, run ctest, package
#   tools/build_deb.sh --skip-tests          package without ctest
#   tools/build_deb.sh --version 0.2.0       package version (default: CMake
#                                            project version + date + git hash)
#   tools/build_deb.sh --output DIR          where the .deb goes (default dist/)
#
# Package contents (prefix /opt/vrrobotics, see CMakeLists.txt install rules):
#   lib/libGazeboOpenXR.so  gz-gui plugin      lib/libVRGrab.so  gz-sim system
#   lib/libopenxr_loader.so.1 (bundled, Ubuntu 22.04's loader is older)
#   profiles/ config/gui.config worlds/
#   /usr/bin/vrrobotics-sim  /usr/bin/vrrobotics-doctor
# Library dependencies come from dpkg-shlibdeps; plugins that Gazebo loads by
# name (physics, Ogre2, GUI plugins, QML modules) are listed below.
#
# Install on the target:  sudo apt install ./vrrobotics-gz-harmonic_*.deb
# (apt pulls the dependencies from the Ubuntu and OSRF Gazebo repositories).
# Not packaged: the WiVRn runtime (flatpak) and its active_runtime.json link,
# see openxr_ws/bash/install_ubutnu22_depen.sh.

set -euo pipefail

ROOT="$(cd "$(dirname "$(readlink -f "${BASH_SOURCE[0]}")")/.." && pwd)"
REPO_ROOT="$(git -C "$ROOT" rev-parse --show-toplevel 2>/dev/null || echo "$ROOT")"
PACKAGE=vrrobotics-gz-harmonic
PREFIX=/opt/vrrobotics
ARCH="$(dpkg --print-architecture)"
OUTPUT="$ROOT/dist"
RUN_TESTS=1
VERSION=""

while [ $# -gt 0 ]; do
    case "$1" in
        --skip-tests) RUN_TESTS=0 ;;
        --version) VERSION="$2"; shift ;;
        --output) OUTPUT="$2"; shift ;;
        -h|--help) sed -n '2,23p' "$0"; exit 0 ;;
        *) echo "Unknown option: $1 (see --help)" >&2; exit 1 ;;
    esac
    shift
done

for tool in cmake dpkg-deb dpkg-shlibdeps; do
    command -v "$tool" >/dev/null || { echo "Missing $tool (apt install cmake dpkg-dev)" >&2; exit 1; }
done

if [ -z "$VERSION" ]; then
    base="$(sed -n 's/^project(VRRobotics VERSION \([0-9.]*\).*/\1/p' "$ROOT/CMakeLists.txt")"
    hash="$(git -C "$ROOT" rev-parse --short HEAD 2>/dev/null || echo local)"
    VERSION="${base:-0.0.0}+git$(date +%Y%m%d).$hash"
fi

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
BUILD="$WORK/build"
STAGE="$WORK/stage"

echo "=== Build $PACKAGE $VERSION ($ARCH) ==="
cmake -S "$ROOT" -B "$BUILD" -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$PREFIX" -DVR_PROFILE_DIR="$PREFIX/profiles" \
    -DBUILD_TESTING="$([ "$RUN_TESTS" = 1 ] && echo ON || echo OFF)"
cmake --build "$BUILD" -j"$(nproc)"
if [ "$RUN_TESTS" = 1 ]; then
    echo "=== ctest ==="
    (cd "$BUILD" && ctest --output-on-failure)
fi

echo "=== Stage ==="
DESTDIR="$STAGE" cmake --install "$BUILD" --strip
mkdir -p "$STAGE/usr/bin"
ln -s "$PREFIX/bin/vrrobotics-sim" "$STAGE/usr/bin/vrrobotics-sim"
ln -s "$PREFIX/bin/vrrobotics-doctor" "$STAGE/usr/bin/vrrobotics-doctor"
DOC="$STAGE/usr/share/doc/$PACKAGE"
mkdir -p "$DOC"
cp "$ROOT/README.md" "$DOC/README.md"
{
    echo "Format: https://www.debian.org/doc/packaging-manuals/copyright-format/1.0/"
    echo "Upstream-Name: VRRobotics (openxr_developers)"
    echo
    echo "Files: *"
    echo "License: AGPL-3.0"
    echo
    echo "Files: $PREFIX/lib/libopenxr_loader.so*"
    echo "License: Apache-2.0"
    echo "Comment: Khronos OpenXR loader built from openxr_sdk_source."
    echo
    echo "License: AGPL-3.0"
    sed 's/^/ /; s/^ $/ ./' "$REPO_ROOT/LICENSE"
} > "$DOC/copyright"

# Every ELF file must find its libraries before it is packaged.
missing="$(cd "$STAGE$PREFIX/lib" && for f in *.so*; do ldd "$f" | grep "not found" || true; done)"
if [ -n "$missing" ]; then
    echo "Unresolved libraries in the staged tree:" >&2
    echo "$missing" >&2
    exit 1
fi

echo "=== Dependencies ==="
# DEBIAN/ marks the package root, so dpkg-shlibdeps resolves $ORIGIN and
# treats the bundled OpenXR loader as part of this package.
mkdir -p "$STAGE/DEBIAN" "$WORK/shlibs/debian"
printf 'Source: %s\n\nPackage: %s\nArchitecture: any\n' "$PACKAGE" "$PACKAGE" \
    > "$WORK/shlibs/debian/control"
shlibs="$(cd "$WORK/shlibs" && dpkg-shlibdeps -O \
    "$STAGE$PREFIX/lib/libGazeboOpenXR.so" "$STAGE$PREFIX/lib/libVRGrab.so" \
    "$STAGE$PREFIX"/lib/libopenxr_loader.so.*.* \
    | sed -n 's/^shlibs:Depends=//p')"
[ -n "$shlibs" ] || { echo "dpkg-shlibdeps found no dependencies" >&2; exit 1; }
# Loaded by name at run time, so invisible to dpkg-shlibdeps.
runtime="gz-tools2, gz-sim8-cli, libgz-sim8-plugins, libgz-physics7-dartsim, \
libgz-rendering8-ogre2, qml-module-qtquick2, qml-module-qtquick-controls2, \
qml-module-qtquick-layouts, qml-module-qtquick-window2"
depends="${shlibs:+$shlibs, }$runtime"
echo "Depends: $depends"

cat > "$STAGE/DEBIAN/control" <<EOF
Package: $PACKAGE
Version: $VERSION
Section: science
Priority: optional
Architecture: $ARCH
Maintainer: ROM Robotics <server01.psa1981@gmail.com>
Installed-Size: $(du -sk --exclude=DEBIAN "$STAGE" | cut -f1)
Depends: $depends
Recommends: flatpak, adb
Homepage: https://github.com/ROM-robotics/openxr_developers
Description: VR (OpenXR) interaction plugins for Gazebo Harmonic
 Gazebo Harmonic GUI plugin (GazeboOpenXR) that renders the world in stereo
 to an OpenXR headset (tested: Meta Quest 3S over WiVRn) with tracked
 controllers, object select/grab/throw, thumbstick locomotion, haptics and a
 VR dashboard, plus the VRGrab gz-sim system plugin.
 .
 Run: vrrobotics-sim [world.sdf]. Check the machine: vrrobotics-doctor.
 Configuration: $PREFIX/profiles/app.yaml (or GZ_OPENXR_PROFILE).
 The OpenXR runtime (WiVRn flatpak) is installed separately.
EOF

mkdir -p "$OUTPUT"
DEB="$OUTPUT/${PACKAGE}_${VERSION}_${ARCH}.deb"
dpkg-deb --root-owner-group --build "$STAGE" "$DEB"

echo
echo "=== Done ==="
dpkg-deb --info "$DEB" | sed -n '/Package:/,/Description:/p'
echo
echo "Install:  sudo apt install $DEB"
echo "Run:      vrrobotics-sim"
