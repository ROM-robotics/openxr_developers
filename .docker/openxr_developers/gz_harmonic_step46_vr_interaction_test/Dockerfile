# romrobotics/openxr_developers:gz_harmonic_step46_vr_interaction_test
# Ubuntu 22.04 + Gazebo Harmonic + WiVRn server (Meta Quest 3S) + step46 VR plugin.
# Build context = repo root (see build_image.sh). Final image has binaries only, no source.

ARG UBUNTU_VERSION=22.04
ARG MY_PROJECT=gazebo_openxr_step46_VR_Interaction
ARG VULKAN_SDK_TAG=v1.4.328
ARG WIVRN_VERSION_TAG=v26.11
ARG LLVM_VERSION=19

# ---------------------------------------------------------------- gz-base
# Gazebo Harmonic (runtime + dev) shared by the plugin builder and the final image.
FROM ubuntu:${UBUNTU_VERSION} AS gz-base
ENV DEBIAN_FRONTEND=noninteractive LANG=C.UTF-8
RUN apt-get -o Acquire::Retries=5 update && apt-get -o Acquire::Retries=5 install -y --no-install-recommends \
        ca-certificates curl wget gnupg lsb-release \
    && curl --retry 10 --retry-all-errors --retry-delay 3 --connect-timeout 20 -fsSL \
        https://packages.osrfoundation.org/gazebo.gpg \
        -o /usr/share/keyrings/pkgs-osrf-archive-keyring.gpg \
    && echo "deb [arch=$(dpkg --print-architecture) signed-by=/usr/share/keyrings/pkgs-osrf-archive-keyring.gpg] http://packages.osrfoundation.org/gazebo/ubuntu-stable $(lsb_release -cs) main" \
        > /etc/apt/sources.list.d/gazebo-stable.list \
    && apt-get -o Acquire::Retries=5 update \
    && apt-get -o Acquire::Retries=5 install -y --no-install-recommends gz-harmonic libstdc++6 \
    && rm -rf /var/lib/apt/lists/*

# ---------------------------------------------------------------- vulkan-build
# WiVRn needs Vulkan headers >= 1.4.304; Ubuntu 22.04 ships 1.3.204.
FROM ubuntu:${UBUNTU_VERSION} AS vulkan-build
ARG VULKAN_SDK_TAG
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
        ca-certificates git build-essential ninja-build pkg-config python3 python3-pip \
        libx11-dev libxcb1-dev libxrandr-dev libwayland-dev \
    && pip3 install --no-cache-dir "cmake>=3.28" \
    && rm -rf /var/lib/apt/lists/*
RUN apt-get update && apt-get install -y --no-install-recommends curl \
    && rm -rf /var/lib/apt/lists/*
RUN curl --retry 10 --retry-all-errors --retry-delay 3 --connect-timeout 20 -fsSL \
        "https://github.com/KhronosGroup/Vulkan-Headers/archive/refs/tags/${VULKAN_SDK_TAG}.tar.gz" \
        -o /tmp/vulkan-headers.tar.gz \
    && mkdir -p /src/Vulkan-Headers \
    && tar -xzf /tmp/vulkan-headers.tar.gz -C /src/Vulkan-Headers --strip-components=1 \
    && rm -f /tmp/vulkan-headers.tar.gz \
    && cmake -S /src/Vulkan-Headers -B /src/Vulkan-Headers/build -GNinja -DCMAKE_INSTALL_PREFIX=/usr/local \
    && cmake --build /src/Vulkan-Headers/build --target install
RUN curl --retry 10 --retry-all-errors --retry-delay 3 --connect-timeout 20 -fsSL \
        "https://github.com/KhronosGroup/Vulkan-Loader/archive/refs/tags/${VULKAN_SDK_TAG}.tar.gz" \
        -o /tmp/vulkan-loader.tar.gz \
    && mkdir -p /src/Vulkan-Loader \
    && tar -xzf /tmp/vulkan-loader.tar.gz -C /src/Vulkan-Loader --strip-components=1 \
    && rm -f /tmp/vulkan-loader.tar.gz \
    && cmake -S /src/Vulkan-Loader -B /src/Vulkan-Loader/build -GNinja \
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr/local -DCMAKE_INSTALL_LIBDIR=lib \
    && cmake --build /src/Vulkan-Loader/build --target install

# ---------------------------------------------------------------- openxr-build
FROM ubuntu:${UBUNTU_VERSION} AS openxr-build
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential cmake ninja-build pkg-config python3 \
        libx11-dev libgl-dev libxxf86vm-dev libxrandr-dev libxcb-glx0-dev \
    && rm -rf /var/lib/apt/lists/*
COPY openxr_sdk_source /src/openxr_sdk_source
RUN cmake -S /src/openxr_sdk_source -B /src/openxr_build -GNinja \
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr/local \
        -DBUILD_TESTS=OFF -DBUILD_API_LAYERS=OFF -DBUILD_CONFORMANCE_TESTS=OFF \
    && cmake --build /src/openxr_build --target install

# ---------------------------------------------------------------- wivrn-build
FROM vulkan-build AS wivrn-build
ARG WIVRN_VERSION_TAG
ARG LLVM_VERSION=19
ARG BOOST_URL=https://github.com/boostorg/boost/releases/download/boost-1.89.0/boost-1.89.0-cmake.tar.xz
ARG BOOST_SHA256=67acec02d0d118b5de9eb441f5fb707b3a1cdd884be00ca24b9a73c995511f74
RUN apt-get -o Acquire::Retries=5 update \
    && apt-get -o Acquire::Retries=5 install -y --no-install-recommends \
        gcc-12 g++-12 bsdextrautils \
        libgl-dev libglx-dev libegl-dev libgles-dev mesa-common-dev \
        libx11-xcb-dev libxcb-randr0-dev \
        libssl-dev libavcodec-dev libavutil-dev libx264-dev libdrm-dev \
        libavahi-client-dev libavahi-glib-dev libeigen3-dev nlohmann-json3-dev \
        libcli11-dev librsvg2-dev libnotify-dev libarchive-dev libpng-dev \
        libudev-dev libglib2.0-dev libglib2.0-dev-bin libusb-1.0-0-dev libhidapi-dev \
        libv4l-dev libbsd-dev libfreetype-dev libharfbuzz-dev libfontconfig-dev \
        glslang-tools spirv-tools xz-utils unzip \
    && rm -rf /var/lib/apt/lists/*
RUN curl --retry 10 --retry-all-errors --retry-delay 3 --connect-timeout 20 -fsSL \
        "${BOOST_URL}" -o /tmp/boost.tar.xz \
    && echo "${BOOST_SHA256}  /tmp/boost.tar.xz" | sha256sum -c - \
    && mkdir -p /src/deps/boost-src \
    && tar -xJf /tmp/boost.tar.xz -C /src/deps/boost-src --strip-components=1 \
    && rm -f /tmp/boost.tar.xz
COPY wivrn/monado-rev /src/wivrn-meta/monado-rev
COPY wivrn/patches /src/wivrn-meta/patches
RUN MONADO_REV="$(tr -d '[:space:]' < /src/wivrn-meta/monado-rev)" \
    && curl --retry 10 --retry-all-errors --retry-delay 3 --connect-timeout 20 -fsSL \
        "https://gitlab.freedesktop.org/monado/monado/-/archive/${MONADO_REV}/monado-${MONADO_REV}.tar.gz" \
        -o /tmp/monado.tar.gz \
    && mkdir -p /src/deps/monado-src \
    && tar -xzf /tmp/monado.tar.gz -C /src/deps/monado-src --strip-components=1 \
    && rm -f /tmp/monado.tar.gz \
    && (cd /src/deps/monado-src && sh /src/wivrn-meta/patches/apply.sh /src/wivrn-meta/patches/monado/*)
RUN apt-get -o Acquire::Retries=5 update \
    && apt-get -o Acquire::Retries=5 install -y --no-install-recommends libopengl-dev gnupg \
    && curl --retry 10 --retry-all-errors --retry-delay 3 --connect-timeout 20 -fsSL \
        https://apt.llvm.org/llvm-snapshot.gpg.key \
        | gpg --dearmor -o /usr/share/keyrings/llvm-archive-keyring.gpg \
    && echo "deb [signed-by=/usr/share/keyrings/llvm-archive-keyring.gpg] http://apt.llvm.org/jammy/ llvm-toolchain-jammy-${LLVM_VERSION} main" \
        > /etc/apt/sources.list.d/llvm.list \
    && apt-get -o Acquire::Retries=5 update \
    && apt-get -o Acquire::Retries=5 install -y --no-install-recommends \
        clang-${LLVM_VERSION} libc++-${LLVM_VERSION}-dev libc++abi-${LLVM_VERSION}-dev \
    && rm -rf /var/lib/apt/lists/*
RUN curl --retry 10 --retry-all-errors --retry-delay 3 --connect-timeout 20 -fsSL \
        "https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz" \
        -o /tmp/json.tar.xz \
    && echo "42f6e95cad6ec532fd372391373363b62a14af6d771056dbfc86160e6dfff7aa  /tmp/json.tar.xz" | sha256sum -c - \
    && mkdir -p /src/nlohmann-json \
    && tar -xJf /tmp/json.tar.xz -C /src/nlohmann-json --strip-components=1 \
    && rm -f /tmp/json.tar.xz \
    && cmake -S /src/nlohmann-json -B /src/nlohmann-json/build -GNinja \
        -DCMAKE_INSTALL_PREFIX=/usr/local -DJSON_BuildTests=OFF \
    && cmake --build /src/nlohmann-json/build --target install
COPY wivrn /src/wivrn
RUN cat <<'EOF' > /src/wivrn_compat.h
#pragma once
#if defined(__cplusplus) && __cplusplus >= 202002L
#include <cstring>
#include <exception>
#include <ranges>
#include <tuple>
#include <utility>

#if !defined(__GLIBC_PREREQ) || !__GLIBC_PREREQ(2, 38)
inline size_t strlcpy(char* dst, const char* src, size_t size) noexcept {
    const size_t len = std::strlen(src);
    if (size > 0) {
        const size_t n = (len >= size) ? (size - 1) : len;
        std::memcpy(dst, src, n);
        dst[n] = '\0';
    }
    return len;
}
#endif

namespace wivrn_compat {
template <std::ranges::view V>
class enumerate_view : public std::ranges::view_interface<enumerate_view<V>> {
    V base_ = V();
    template <bool Const>
    class iterator {
        using Base = std::conditional_t<Const, const V, V>;
        std::ranges::iterator_t<Base> cur_{};
        std::ranges::range_difference_t<Base> idx_ = 0;
    public:
        using difference_type = std::ranges::range_difference_t<Base>;
        using value_type = std::tuple<difference_type, std::ranges::range_value_t<Base>>;
        iterator() = default;
        constexpr explicit iterator(std::ranges::iterator_t<Base> it, difference_type n = 0)
            : cur_(std::move(it)), idx_(n) {}
        constexpr auto operator*() const {
            return std::tuple<difference_type, std::ranges::range_reference_t<Base>>(idx_, *cur_);
        }
        constexpr iterator& operator++() { ++cur_; ++idx_; return *this; }
        constexpr void operator++(int) { ++*this; }
        friend constexpr bool operator==(const iterator& a, const std::ranges::sentinel_t<Base>& s) {
            return a.cur_ == s;
        }
    };
public:
    enumerate_view() requires std::default_initializable<V> = default;
    constexpr explicit enumerate_view(V base) : base_(std::move(base)) {}
    constexpr auto begin() { return iterator<false>(std::ranges::begin(base_)); }
    constexpr auto end() { return std::ranges::end(base_); }
    constexpr auto begin() const requires std::ranges::range<const V> { return iterator<true>(std::ranges::begin(base_)); }
    constexpr auto end() const requires std::ranges::range<const V> { return std::ranges::end(base_); }
};
template <class R>
enumerate_view(R&&) -> enumerate_view<std::views::all_t<R>>;
} // namespace wivrn_compat
#endif
EOF
RUN rm -rf /src/wivrn/.git /src/wivrn/build* \
    && sed -i '/#include <gio\/gio.h>/a #include <gio/gunixfdlist.h>' /src/wivrn/server/sleep_inhibitor.cpp \
    && sed -i 's|<bits/unique_lock.h>|<mutex>|g' /src/wivrn/server/encoder/video_encoder_nvenc_shared_state.cpp \
    && grep -rl 'std::ranges::enumerate_view' /src/wivrn | xargs -r sed -i 's/std::ranges::enumerate_view/wivrn_compat::enumerate_view/g' \
    && CC=clang-${LLVM_VERSION} CXX=clang++-${LLVM_VERSION} cmake -S /src/wivrn -B /src/wivrn-build -GNinja \
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/opt/wivrn \
        -DCMAKE_CXX_FLAGS="-stdlib=libc++ -fexperimental-library -include /src/wivrn_compat.h" \
        -DCMAKE_EXE_LINKER_FLAGS="-stdlib=libc++ -fexperimental-library" \
        -DCMAKE_SHARED_LINKER_FLAGS="-stdlib=libc++ -fexperimental-library" \
        -DFETCHCONTENT_FULLY_DISCONNECTED=ON -DFETCHCONTENT_BASE_DIR=/src/deps \
        -DGIT_TAG=${WIVRN_VERSION_TAG} \
        -DWIVRN_OPTIMIZE_SHADERS=OFF \
        -DWIVRN_BUILD_CLIENT=OFF -DWIVRN_BUILD_SERVER=ON -DWIVRN_BUILD_DASHBOARD=OFF \
        -DWIVRN_BUILD_WIVRNCTL=OFF -DWIVRN_USE_PIPEWIRE=OFF -DWIVRN_USE_VAAPI=OFF \
        -DWIVRN_USE_SYSTEM_BOOST=OFF -DWIVRN_USE_SYSTEM_OPENXR=OFF \
        -DWIVRN_FEATURE_STEAMVR_LIGHTHOUSE=OFF -DWIVRN_FEATURE_SOLARXR=OFF \
    && cmake --build /src/wivrn-build \
    && cmake --install /src/wivrn-build

# ---------------------------------------------------------------- plugin-build
FROM gz-base AS plugin-build
ARG MY_PROJECT
RUN apt-get -o Acquire::Retries=5 update && apt-get -o Acquire::Retries=5 install -y --no-install-recommends \
        build-essential cmake pkg-config git \
        qtbase5-dev qtdeclarative5-dev qtquickcontrols2-5-dev \
        libx11-dev libgl-dev libglx-dev \
    && rm -rf /var/lib/apt/lists/*
RUN apt-get -o Acquire::Retries=5 update \
    && apt-get -o Acquire::Retries=5 install -y --no-install-recommends libopengl-dev \
    && rm -rf /var/lib/apt/lists/*
COPY --from=openxr-build /usr/local/ /usr/local/
COPY openxr_ws/gz-harmonic/${MY_PROJECT} /src/${MY_PROJECT}
RUN cmake -S /src/${MY_PROJECT} -B /src/build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF \
    && cmake --build /src/build -j"$(nproc)" --target GazeboOpenXR VRGrab

# ---------------------------------------------------------------- final image
FROM gz-base AS final
ARG MY_PROJECT
ARG LLVM_VERSION
ARG USER_UID=1000
ARG USER_GID=1000
ENV DEBIAN_FRONTEND=noninteractive

# Runtime libraries: Qt5/QML for the Gazebo GUI, X11/GL, WiVRn server, Quest USB (adb), mDNS.
RUN apt-get -o Acquire::Retries=5 update && apt-get -o Acquire::Retries=5 install -y --no-install-recommends \
        sudo adb dbus avahi-daemon procps iproute2 \
        libgl1 libopengl0 libglx0 libegl1 libglvnd0 libgles2 libvulkan1 mesa-vulkan-drivers libxkbcommon-x11-0 \
        libxcb-xinerama0 libxcb-icccm4 libxcb-image0 libxcb-keysyms1 libxcb-render-util0 libxcb-xkb1 \
        qml-module-qtquick2 qml-module-qtquick-controls2 qml-module-qtquick-layouts \
        qml-module-qtquick-window2 qml-module-qtquick-templates2 qml-module-qt-labs-folderlistmodel \
        qml-module-qt-labs-settings qml-module-qtquick-dialogs \
        libavcodec58 libavutil56 libx264-163 libdrm2 libavahi-client3 libavahi-glib1 \
        librsvg2-2 libnotify4 libarchive13 libpng16-16 libudev1 libusb-1.0-0 libhidapi-hidraw0 \
        libv4l-0 libbsd0 libssl3 libglib2.0-0 libfreetype6 libharfbuzz0b libfontconfig1 \
    && rm -rf /var/lib/apt/lists/*

COPY --from=vulkan-build /usr/local/lib/libvulkan.so* /usr/local/lib/
COPY --from=openxr-build /usr/local/lib/libopenxr_loader.so* /usr/local/lib/
COPY --from=wivrn-build /usr/lib/llvm-${LLVM_VERSION}/lib/libc++.so.1* /usr/lib/llvm-${LLVM_VERSION}/lib/libc++abi.so.1* /usr/lib/llvm-${LLVM_VERSION}/lib/libunwind.so.1* /usr/local/lib/
COPY --from=wivrn-build /opt/wivrn /opt/wivrn
RUN ldconfig

RUN groupadd --gid ${USER_GID} mr_robot \
    && useradd --uid ${USER_UID} --gid ${USER_GID} --create-home --shell /bin/bash \
        --groups video,audio,plugdev mr_robot \
    && echo "mr_robot ALL=(ALL) NOPASSWD:ALL" > /etc/sudoers.d/mr_robot \
    && chmod 0440 /etc/sudoers.d/mr_robot \
    && install -d -o mr_robot -g mr_robot -m 0700 /run/user/${USER_UID}

ENV REPO_DIR=/home/mr_robot/Desktop/Git/openxr_developers
ENV PROJECT_DIR=${REPO_DIR}/openxr_ws/gz-harmonic/${MY_PROJECT}
RUN install -d -o mr_robot -g mr_robot ${PROJECT_DIR}/build

# Binaries only: plugins + runtime config + world, no source.
COPY --from=plugin-build --chown=mr_robot:mr_robot /src/build/libGazeboOpenXR.so /src/build/libVRGrab.so ${PROJECT_DIR}/build/
COPY --chown=mr_robot:mr_robot openxr_ws/gz-harmonic/${MY_PROJECT}/config ${PROJECT_DIR}/config
COPY --chown=mr_robot:mr_robot openxr_ws/gz-harmonic/${MY_PROJECT}/worlds ${PROJECT_DIR}/worlds

COPY --chown=mr_robot:mr_robot .docker/openxr_developers/gz_harmonic_step46_vr_interaction_test/bash_vr /home/mr_robot/.bash_vr
COPY .docker/openxr_developers/gz_harmonic_step46_vr_interaction_test/entrypoint.sh /usr/local/bin/vr_entrypoint.sh
RUN chmod +x /usr/local/bin/vr_entrypoint.sh \
    && chown -R mr_robot:mr_robot /home/mr_robot \
    && ldd ${PROJECT_DIR}/build/libGazeboOpenXR.so | (! grep "not found") \
    && ldd ${PROJECT_DIR}/build/libVRGrab.so | (! grep "not found") \
    && ldd /opt/wivrn/bin/wivrn-server | (! grep "not found") \
    && ldd /opt/wivrn/lib/wivrn/libopenxr_wivrn.so | (! grep "not found") \
    && ldd /opt/wivrn/lib/wivrn/libmonado_wivrn.so | (! grep "not found")

ENV MY_PROJECT=${MY_PROJECT} \
    MY_WORLD=vr_interaction.sdf \
    NVIDIA_VISIBLE_DEVICES=all \
    NVIDIA_DRIVER_CAPABILITIES=all \
    QT_X11_NO_MITSHM=1

USER mr_robot
WORKDIR ${REPO_DIR}
ENTRYPOINT ["/usr/local/bin/vr_entrypoint.sh"]
