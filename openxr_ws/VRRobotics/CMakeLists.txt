cmake_minimum_required(VERSION 3.21)

project(VRRobotics VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC OFF)
set(CMAKE_AUTORCC OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

find_package(gz-math7 REQUIRED)
find_package(yaml-cpp REQUIRED)
find_package(OpenGL REQUIRED)
find_package(OpenXR REQUIRED)
if(UNIX AND NOT APPLE)
    find_package(X11 REQUIRED)
endif()
find_package(Qt5 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2)
find_package(gz-gui8 REQUIRED)
find_package(gz-rendering8 REQUIRED)
find_package(gz-plugin2 REQUIRED COMPONENTS register)
find_package(gz-transport13 REQUIRED)
find_package(gz-msgs10 REQUIRED)
find_package(gz-sim8 REQUIRED)

# Every include is relative to the project root, e.g.
#   #include "core/controller/ControllerManager.hh"
set(VR_ROOT ${CMAKE_CURRENT_SOURCE_DIR})

# Where the plugin looks for app.yaml when GZ_OPENXR_PROFILE is not set.
# The source tree by default; packages set it to the installed profiles.
set(VR_PROFILE_DIR "${VR_ROOT}/profiles" CACHE PATH
    "Default directory of the YAML profiles (app.yaml)")

# ---------------------------------------------------------------------------
# vr_core: simulator-, headset- and OS-independent logic.
# Links gz-math only. It must never see gz-rendering, OpenXR or Qt headers.
# ---------------------------------------------------------------------------
add_library(vr_core STATIC
    core/CoreEngine.cc
    core/controller/Bindings.cc
    core/controller/ControllerManager.cc
    core/controller/InteractionMode.cc
    core/grasping/GraspingManager.cc
    core/haptics/HapticManager.cc
    core/interaction/InteractionManager.cc
    core/locomotion/LocomotionManager.cc
    core/timing/FrameCoordinator.cc
    core/tracking/HmdCalibration.cc
    core/tracking/TrackingOrigin.cc
    core/types/InputFrame.cc
    core/visualization/VisualizationManager.cc
)
target_include_directories(vr_core PUBLIC ${VR_ROOT})
target_link_libraries(vr_core PUBLIC gz-math7::gz-math7)

# ---------------------------------------------------------------------------
# vr_config: Settings (defaults -> profile -> env), YAML profiles, validation,
# requirement checks, legacy controls.conf reader.
# ---------------------------------------------------------------------------
add_library(vr_config STATIC
    config/LegacyControlsConf.cc
    config/ProfileLoader.cc
    config/ProfileValidator.cc
    config/RequirementChecker.cc
    config/Settings.cc
)
target_link_libraries(vr_config PUBLIC vr_core yaml-cpp)
target_compile_definitions(vr_config PRIVATE
    VR_PROFILE_DIR="${VR_PROFILE_DIR}")

# ---------------------------------------------------------------------------
# vr_platform: OS backend, selected at compile time. Windows (WGL, registry
# runtime discovery, %APPDATA%) is Phase 10 and not written yet.
# ---------------------------------------------------------------------------
if(UNIX AND NOT APPLE)
    add_library(vr_platform STATIC
        platform/linux/LinuxGraphicsContext.cc
        platform/linux/LinuxPlatform.cc
        platform/linux/LinuxRuntimeDiscovery.cc
        platform/linux/LinuxSystemTelemetry.cc
    )
    target_link_libraries(vr_platform
        PUBLIC vr_core
        PRIVATE OpenXR::headers OpenGL::GL OpenGL::GLX X11::X11 ${CMAKE_DL_LIBS})
else()
    message(FATAL_ERROR "Only the Linux platform backend exists (see REFACTOR.md Phase 10)")
endif()

# ---------------------------------------------------------------------------
# vr_graphics_gl: OpenGL texture blit / validation / upload. No GLX/WGL.
# ---------------------------------------------------------------------------
add_library(vr_graphics_gl STATIC
    graphics/opengl/OpenGLBackend.cc
    graphics/opengl/TextureBlit.cc
    graphics/opengl/TextureValidation.cc
)
target_include_directories(vr_graphics_gl PUBLIC ${VR_ROOT})
target_link_libraries(vr_graphics_gl PRIVATE OpenGL::GL)

# ---------------------------------------------------------------------------
# vr_xr: OpenXR driver (instance, session, swapchain, frame loop, actions,
# haptics, quad layer) + device-specific extensions. No GL/GLX/X11 code:
# the GL context binding comes from vr_platform, copies from vr_graphics_gl.
# ---------------------------------------------------------------------------
add_library(vr_xr STATIC
    xr/openxr/OpenXRDriver.cc
    xr/openxr/XRActionSet.cc
    xr/openxr/XRFrameLoop.cc
    xr/openxr/XRHaptic.cc
    xr/openxr/XRInstance.cc
    xr/openxr/XRQuadLayer.cc
    xr/openxr/XRSession.cc
    xr/openxr/XRSwapchain.cc
    xr/devices/meta_quest/QuestCapabilities.cc
    xr/devices/meta_quest/QuestExtensions.cc
)
target_link_libraries(vr_xr PUBLIC vr_core OpenXR::openxr_loader)

# ---------------------------------------------------------------------------
# vr_dashboard: dashboard image worker (QImage/QPainter, so Qt) - kept out of
# vr_core so the core stays Qt-free.
# ---------------------------------------------------------------------------
add_library(vr_dashboard STATIC
    core/visualization/dashboard/Dashboard.cc
    core/visualization/dashboard/DashboardRenderer.cc
    core/visualization/dashboard/RobotTelemetrySource.cc
)
target_link_libraries(vr_dashboard PUBLIC vr_core Qt5::Gui)

# ---------------------------------------------------------------------------
# vr_gz_gui: Gazebo Harmonic, GUI process (camera, raycast, visuals,
# transport). vr_gz_server: Gazebo Harmonic, server process (VRGrab system).
# ---------------------------------------------------------------------------
add_library(vr_gz_gui STATIC
    simulators/gazebo_harmonic/gui/GazeboCamera.cc
    simulators/gazebo_harmonic/gui/GazeboDriver.cc
    simulators/gazebo_harmonic/gui/GazeboRaycast.cc
    simulators/gazebo_harmonic/gui/GazeboRobotTelemetrySource.cc
    simulators/gazebo_harmonic/gui/GazeboScene.cc
    simulators/gazebo_harmonic/gui/GazeboTransport.cc
    simulators/gazebo_harmonic/gui/GazeboVisualization.cc
)
target_link_libraries(vr_gz_gui PUBLIC
    vr_core
    gz-rendering8::gz-rendering8
    gz-transport13::gz-transport13
    gz-msgs10::gz-msgs10)

add_library(VRGrab SHARED simulators/gazebo_harmonic/server/VRGrabSystem.cc)
target_include_directories(VRGrab PRIVATE ${VR_ROOT})
target_link_libraries(VRGrab PRIVATE
    gz-sim8::gz-sim8
    gz-transport13::gz-transport13
    gz-msgs10::gz-msgs10
    gz-math7::gz-math7
    gz-plugin2::register)
set_target_properties(VRGrab PROPERTIES LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

# ---------------------------------------------------------------------------
# GazeboOpenXR: the gz-gui plugin = composition root (no main()).
# The library name and QML resource path stay "GazeboOpenXR" so existing
# gui.config files keep loading it.
# ---------------------------------------------------------------------------
qt5_wrap_cpp(VR_MOC_SOURCES app/GazeboOpenXRPlugin.hh)
qt5_add_resources(VR_QRC_SOURCES app/GazeboOpenXR.qrc)
add_library(GazeboOpenXR SHARED
    app/GazeboOpenXRPlugin.cc
    app/VRRenderLoop.cc
    ${VR_MOC_SOURCES}
    ${VR_QRC_SOURCES}
)
target_link_libraries(GazeboOpenXR PRIVATE
    vr_core vr_config vr_dashboard vr_platform vr_graphics_gl vr_xr vr_gz_gui
    gz-gui8::gz-gui8
    gz-plugin2::register
    Qt5::Core Qt5::Gui Qt5::Qml Qt5::Quick Qt5::QuickControls2)
target_compile_definitions(GazeboOpenXR PRIVATE
    VR_GZ_SIM_VERSION="${gz-sim8_VERSION}")
target_link_options(GazeboOpenXR PRIVATE "-Wl,--no-undefined")
set_target_properties(GazeboOpenXR PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

# ---------------------------------------------------------------------------
# tools
# ---------------------------------------------------------------------------
add_executable(TextureRenderingDiagnostic tools/TextureRenderingDiagnostic.cc)
target_link_libraries(TextureRenderingDiagnostic PRIVATE
    vr_gz_gui vr_graphics_gl OpenGL::GL X11::X11)

# ---------------------------------------------------------------------------
# Install layout (used by tools/build_deb.sh with prefix /opt/vrrobotics):
#   lib/       GazeboOpenXR + VRGrab plugins, bundled OpenXR loader
#   profiles/  YAML profiles          config/  gui.config
#   worlds/    SDF worlds             bin/     vrrobotics-sim, vrrobotics-doctor
# The plugins find the bundled loader through RUNPATH $ORIGIN.
# ---------------------------------------------------------------------------
set_target_properties(GazeboOpenXR VRGrab PROPERTIES INSTALL_RPATH "$ORIGIN")
install(TARGETS GazeboOpenXR VRGrab LIBRARY DESTINATION lib)
install(IMPORTED_RUNTIME_ARTIFACTS OpenXR::openxr_loader LIBRARY DESTINATION lib)
install(DIRECTORY profiles/ DESTINATION profiles)
install(FILES simulators/gazebo_harmonic/config/gui.config DESTINATION config)
install(DIRECTORY simulators/gazebo_harmonic/worlds/ DESTINATION worlds)
install(PROGRAMS tools/vrrobotics-sim DESTINATION bin)
install(PROGRAMS tools/doctor.sh DESTINATION bin RENAME vrrobotics-doctor)

include(CTest)
if(BUILD_TESTING)
    function(vr_unit_test name)
        add_executable(${name} tests/unit/${name}.cc)
        target_link_libraries(${name} PRIVATE ${ARGN})
        add_test(NAME ${name} COMMAND ${name})
    endfunction()

    vr_unit_test(SelectionLogicTest vr_core)
    vr_unit_test(GrabLogicTest vr_core)
    vr_unit_test(ObjectGrabTest vr_core)
    vr_unit_test(LocomotionTest vr_core)
    vr_unit_test(CoordinateTransformerTest vr_core)
    vr_unit_test(CoreEngineTest vr_core)
    vr_unit_test(ConfigTest vr_config)
    vr_unit_test(PluginStateMachineTest vr_core)
    target_compile_definitions(ConfigTest PRIVATE
        PROFILE_DIR="${VR_ROOT}/profiles"
        LEGACY_CONTROLS_CONF="${VR_ROOT}/tests/data/controls.conf")

    function(vr_integration_test name)
        add_executable(${name} tests/integration/${name}.cc)
        target_link_libraries(${name} PRIVATE ${ARGN})
        add_test(NAME ${name} COMMAND ${name})
    endfunction()

    vr_integration_test(TextureValidationTest vr_graphics_gl
        OpenGL::GL OpenGL::GLX X11::X11)
    set_tests_properties(TextureValidationTest PROPERTIES SKIP_RETURN_CODE 77)

    # Fake OpenXR runtime + fake GLX entry points defined in the test.
    vr_integration_test(OpenXRDriverTest vr_xr vr_platform
        OpenGL::GL OpenGL::GLX X11::X11)

    vr_integration_test(GazeboFrameTest vr_gz_gui vr_graphics_gl X11::X11)
    set_tests_properties(GazeboFrameTest PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 60)

    vr_integration_test(GazeboTransportTest vr_gz_gui)
    set_tests_properties(GazeboTransportTest PROPERTIES
        ENVIRONMENT "GZ_PARTITION=vr_transport_test" TIMEOUT 30)

    vr_integration_test(VRGrabSystemTest
        gz-sim8::gz-sim8 gz-transport13::gz-transport13 gz-msgs10::gz-msgs10
        gz-math7::gz-math7)
    target_compile_definitions(VRGrabSystemTest PRIVATE
        WORLD_FILE="${VR_ROOT}/tests/data/vr_grab_test.sdf")
    add_dependencies(VRGrabSystemTest VRGrab)
    set_tests_properties(VRGrabSystemTest PROPERTIES
        ENVIRONMENT "GZ_SIM_SYSTEM_PLUGIN_PATH=$<TARGET_FILE_DIR:VRGrab>;GZ_PARTITION=vr_grab_test"
        TIMEOUT 120)

    vr_integration_test(TelemetryTest vr_dashboard vr_platform vr_gz_gui)

    vr_integration_test(DashboardRendererTest vr_dashboard vr_gz_gui)
    set_tests_properties(DashboardRendererTest PROPERTIES
        ENVIRONMENT "DASHBOARD_PNG_DIR=${CMAKE_BINARY_DIR}")

    vr_integration_test(GuiLayoutTest gz-gui8::gz-gui8 Qt5::Quick)
    add_dependencies(GuiLayoutTest GazeboOpenXR)
    set_tests_properties(GuiLayoutTest PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;GZ_GUI_PLUGIN_PATH=$<TARGET_FILE_DIR:GazeboOpenXR>")

    vr_integration_test(CoordinatedRenderGuiTest
        gz-gui8::gz-gui8 gz-rendering8::gz-rendering8 Qt5::Quick
        OpenGL::GL OpenGL::GLX X11::X11)
    add_dependencies(CoordinatedRenderGuiTest GazeboOpenXR)
    set_tests_properties(CoordinatedRenderGuiTest PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=xcb;GZ_GUI_PLUGIN_PATH=$<TARGET_FILE_DIR:GazeboOpenXR>"
        SKIP_RETURN_CODE 77
        TIMEOUT 45)

    add_test(NAME TextureRenderingDiagnostic COMMAND TextureRenderingDiagnostic)
    set_tests_properties(TextureRenderingDiagnostic PROPERTIES SKIP_RETURN_CODE 77)
endif()
