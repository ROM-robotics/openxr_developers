# romrobotics/openxr_developers:gz_harmonic_step46_vr_interaction_test
# Ubuntu 22.04 + Gazebo Harmonic + WiVRn server (Meta Quest 3S) + step46 VR plugin.
# Build context = repo root (see build_image.sh). Final image has binaries only, no source.

ARG UBUNTU_VERSION=22.04
ARG MY_PROJECT=gazebo_openxr_step46_VR_Interaction
ARG VULKAN_SDK_TAG=v1.4.328
ARG WIVRN_VERSION_TAG=v26.11
ARG GCC_VERSION=14

# ---------------------------------------------------------------- gz-base
# Gazebo Harmonic (runtime + dev) shared by the plugin builder and the final image.
FROM ubuntu:${UBUNTU_VERSION} AS gz-base
ENV DEBIAN_FRONTEND=noninteractive LANG=C.UTF-8
RUN apt-get update && apt-get install -y --no-install-recommends \
        ca-certificates curl wget gnupg lsb-release software-properties-common \
    && wget -q https://packages.osrfoundation.org/gazebo.gpg \
        -O /usr/share/keyrings/pkgs-osrf-archive-keyring.gpg \
    && echo "deb [arch=$(dpkg --print-architecture) signed-by=/usr/share/keyrings/pkgs-osrf-archive-keyring.gpg] http://packages.osrfoundation.org/gazebo/ubuntu-stable $(lsb_release -cs) main" \
        > /etc/apt/sources.list.d/gazebo-stable.list \
    && add-apt-repository -y ppa:ubuntu-toolchain-r/test \
    && apt-get update \
    && apt-get install -y --no-install-recommends gz-harmonic libstdc++6 \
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
RUN git clone --depth 1 --branch ${VULKAN_SDK_TAG} https://github.com/KhronosGroup/Vulkan-Headers.git /src/Vulkan-Headers \
    && cmake -S /src/Vulkan-Headers -B /src/Vulkan-Headers/build -GNinja -DCMAKE_INSTALL_PREFIX=/usr/local \
    && cmake --build /src/Vulkan-Headers/build --target install
RUN git clone --depth 1 --branch ${VULKAN_SDK_TAG} https://github.com/KhronosGroup/Vulkan-Loader.git /src/Vulkan-Loader \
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
ARG GCC_VERSION
RUN apt-get update && apt-get install -y --no-install-recommends software-properties-common \
    && add-apt-repository -y ppa:ubuntu-toolchain-r/test \
    && apt-get update && apt-get install -y --no-install-recommends \
        gcc-${GCC_VERSION} g++-${GCC_VERSION} \
        libssl-dev libavcodec-dev libavutil-dev libx264-dev libdrm-dev \
        libavahi-client-dev libavahi-glib-dev libeigen3-dev nlohmann-json3-dev \
        libcli11-dev librsvg2-dev libnotify-dev libarchive-dev libpng-dev \
        libudev-dev libglib2.0-dev libglib2.0-dev-bin libusb-1.0-0-dev libhidapi-dev \
        libv4l-dev libbsd-dev libfreetype-dev libharfbuzz-dev libfontconfig-dev \
        glslang-tools spirv-tools xz-utils unzip \
    && rm -rf /var/lib/apt/lists/*
COPY wivrn /src/wivrn
RUN rm -rf /src/wivrn/.git /src/wivrn/build* \
    && CC=gcc-${GCC_VERSION} CXX=g++-${GCC_VERSION} cmake -S /src/wivrn -B /src/wivrn-build -GNinja \
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/opt/wivrn \
        -DGIT_TAG=${WIVRN_VERSION_TAG} \
        -DWIVRN_BUILD_CLIENT=OFF -DWIVRN_BUILD_SERVER=ON -DWIVRN_BUILD_DASHBOARD=OFF \
        -DWIVRN_BUILD_WIVRNCTL=OFF -DWIVRN_USE_PIPEWIRE=OFF -DWIVRN_USE_VAAPI=OFF \
        -DWIVRN_USE_SYSTEM_BOOST=OFF -DWIVRN_USE_SYSTEM_OPENXR=OFF \
        -DWIVRN_FEATURE_STEAMVR_LIGHTHOUSE=OFF -DWIVRN_FEATURE_SOLARXR=OFF \
    && cmake --build /src/wivrn-build \
    && cmake --install /src/wivrn-build

# ---------------------------------------------------------------- plugin-build
FROM gz-base AS plugin-build
ARG MY_PROJECT
RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential cmake pkg-config git \
        qtbase5-dev qtdeclarative5-dev qtquickcontrols2-5-dev \
        libx11-dev libgl-dev libglx-dev \
    && rm -rf /var/lib/apt/lists/*
COPY --from=openxr-build /usr/local/ /usr/local/
COPY openxr_ws/gz-harmonic/${MY_PROJECT} /src/${MY_PROJECT}
RUN cmake -S /src/${MY_PROJECT} -B /src/build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF \
    && cmake --build /src/build -j"$(nproc)" --target GazeboOpenXR VRGrab

# ---------------------------------------------------------------- final image
FROM gz-base AS final
ARG MY_PROJECT
ARG USER_UID=1000
ARG USER_GID=1000
ENV DEBIAN_FRONTEND=noninteractive

# Runtime libraries: Qt5/QML for the Gazebo GUI, X11/GL, WiVRn server, Quest USB (adb), mDNS.
RUN apt-get update && apt-get install -y --no-install-recommends \
        sudo adb dbus avahi-daemon procps iproute2 \
        libgl1 libglx0 libegl1 libglvnd0 libgles2 libvulkan1 mesa-vulkan-drivers libxkbcommon-x11-0 \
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
    && ldd ${PROJECT_DIR}/build/libGazeboOpenXR.so | (! grep "not found") \
    && ldd /opt/wivrn/bin/wivrn-server | (! grep "not found") \
    && ldd /opt/wivrn/lib/wivrn/libopenxr_wivrn.so | (! grep "not found")

ENV MY_PROJECT=${MY_PROJECT} \
    MY_WORLD=vr_interaction.sdf \
    NVIDIA_VISIBLE_DEVICES=all \
    NVIDIA_DRIVER_CAPABILITIES=all \
    QT_X11_NO_MITSHM=1

USER mr_robot
WORKDIR ${REPO_DIR}
ENTRYPOINT ["/usr/local/bin/vr_entrypoint.sh"]
