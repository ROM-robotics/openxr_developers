cmake_minimum_required(VERSION 3.16)

project(GazeboOpenXR LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC OFF)
set(CMAKE_AUTORCC OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

find_package(Qt5 REQUIRED COMPONENTS
    Core
    Gui
    Qml
    Quick
    QuickControls2
)

find_package(gz-gui8 REQUIRED)
find_package(gz-rendering8 REQUIRED)
find_package(gz-plugin2 REQUIRED COMPONENTS register)
find_package(OpenXR REQUIRED)
find_package(OpenGL REQUIRED)
find_package(X11 REQUIRED)
find_package(gz-math7 REQUIRED)
find_package(gz-transport13 REQUIRED)
find_package(gz-msgs10 REQUIRED)
find_package(gz-sim8 REQUIRED)

qt5_wrap_cpp(MOC_SOURCES
    include/GazeboOpenXR.hh
)

qt5_add_resources(QRC_SOURCES
    GazeboOpenXR.qrc
)

add_library(GazeboOpenXR SHARED
    src/GazeboOpenXR.cc
    src/XRRuntime.cc
    src/XRInput.cc
    src/XRCamera.cc
    src/XRControllerRenderer.cc
    src/XRInteractionManager.cc
    src/XRWorldBridge.cc
    src/XRQuadLayer.cc
    src/RobotTelemetrySource.cc
    src/SystemTelemetry.cc
    src/DashboardRenderer.cc
    src/XRDashboard.cc
    src/XRControls.cc
    src/TextureValidation.cc
    src/TextureBlit.cc
    src/QuestCalibration.cc
    ${MOC_SOURCES}
    ${QRC_SOURCES}
)

target_include_directories(GazeboOpenXR PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(GazeboOpenXR PRIVATE
    gz-gui8::gz-gui8
    gz-rendering8::gz-rendering8
    gz-transport13::gz-transport13
    gz-msgs10::gz-msgs10
    gz-plugin2::register
    OpenXR::openxr_loader
    OpenGL::GL
    OpenGL::GLX
    X11::X11
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::Quick
    Qt5::QuickControls2
    gz-math7::gz-math7
    ${CMAKE_DL_LIBS}
)

target_link_options(GazeboOpenXR PRIVATE
    "-Wl,--no-undefined"
)

set_target_properties(GazeboOpenXR PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
)

# Server-side system plugin that holds a grabbed model (loaded by the world).
add_library(VRGrab SHARED src/VRGrabSystem.cc)
target_include_directories(VRGrab PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(VRGrab PRIVATE
    gz-sim8::gz-sim8
    gz-transport13::gz-transport13
    gz-msgs10::gz-msgs10
    gz-math7::gz-math7
    gz-plugin2::register
)
set_target_properties(VRGrab PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)

add_executable(TextureRenderingDiagnostic
    src/TextureRenderingDiagnostic.cc
    src/XRCamera.cc
    src/XRControllerRenderer.cc
    src/XRInteractionManager.cc
    src/TextureValidation.cc
    src/TextureBlit.cc
)
target_include_directories(TextureRenderingDiagnostic PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(TextureRenderingDiagnostic PRIVATE
    gz-rendering8::gz-rendering8
    OpenGL::GL
    OpenGL::GLX
    X11::X11
)

include(CTest)
if(BUILD_TESTING)
    add_executable(XRRuntimeSwapchainTest
        tests/XRRuntimeSwapchainTest.cc
        src/XRRuntime.cc
        src/XRInput.cc
        src/XRQuadLayer.cc
    )
    target_include_directories(XRRuntimeSwapchainTest PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(XRRuntimeSwapchainTest PRIVATE
        OpenXR::openxr_loader
        OpenGL::GL
        OpenGL::GLX
        X11::X11
        gz-math7::gz-math7
    )
    add_test(NAME XRRuntimeSwapchainTest COMMAND XRRuntimeSwapchainTest)

    add_executable(GuiLayoutTest tests/GuiLayoutTest.cc)
    target_link_libraries(GuiLayoutTest PRIVATE gz-gui8::gz-gui8 Qt5::Quick)
    add_dependencies(GuiLayoutTest GazeboOpenXR)
    add_test(NAME GuiLayoutTest COMMAND GuiLayoutTest)
    set_tests_properties(GuiLayoutTest PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;GZ_GUI_PLUGIN_PATH=$<TARGET_FILE_DIR:GazeboOpenXR>"
    )

    add_test(NAME TextureRenderingDiagnostic COMMAND TextureRenderingDiagnostic)
    set_tests_properties(TextureRenderingDiagnostic PROPERTIES SKIP_RETURN_CODE 77)

    add_executable(CoordinatedRenderGuiTest tests/CoordinatedRenderGuiTest.cc)
    target_link_libraries(CoordinatedRenderGuiTest PRIVATE
        gz-gui8::gz-gui8 gz-rendering8::gz-rendering8 Qt5::Quick
        OpenGL::GL OpenGL::GLX X11::X11
    )
    add_dependencies(CoordinatedRenderGuiTest GazeboOpenXR)
    add_test(NAME CoordinatedRenderGuiTest COMMAND CoordinatedRenderGuiTest)
    set_tests_properties(CoordinatedRenderGuiTest PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=xcb;GZ_GUI_PLUGIN_PATH=$<TARGET_FILE_DIR:GazeboOpenXR>"
        SKIP_RETURN_CODE 77
        TIMEOUT 45
    )

    add_executable(TextureValidationTest
        tests/TextureValidationTest.cc
        src/TextureValidation.cc
        src/TextureBlit.cc
    )
    target_include_directories(TextureValidationTest PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(TextureValidationTest PRIVATE OpenGL::GL OpenGL::GLX X11::X11)
    add_test(NAME TextureValidationTest COMMAND TextureValidationTest)
    set_tests_properties(TextureValidationTest PROPERTIES SKIP_RETURN_CODE 77)

    add_executable(XRControllerMapperTest tests/XRControllerMapperTest.cc)
    target_include_directories(XRControllerMapperTest PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(XRControllerMapperTest PRIVATE
        OpenXR::openxr_loader
        gz-math7::gz-math7
    )
    add_test(NAME XRControllerMapperTest COMMAND XRControllerMapperTest)

    add_executable(XRControllerRendererTest
        tests/XRControllerRendererTest.cc
        src/XRCamera.cc
        src/XRControllerRenderer.cc
        src/XRInteractionManager.cc
        src/TextureValidation.cc
        src/TextureBlit.cc
    )
    target_include_directories(XRControllerRendererTest PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(XRControllerRendererTest PRIVATE
        gz-rendering8::gz-rendering8
        OpenGL::GL
        OpenGL::GLX
        X11::X11
    )
    add_test(NAME XRControllerRendererTest COMMAND XRControllerRendererTest)
    set_tests_properties(XRControllerRendererTest PROPERTIES
        SKIP_RETURN_CODE 77
        TIMEOUT 60
    )

    add_executable(XRSelectionLogicTest tests/XRSelectionLogicTest.cc)
    target_include_directories(XRSelectionLogicTest PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    add_test(NAME XRSelectionLogicTest COMMAND XRSelectionLogicTest)

    add_executable(XRGrabLogicTest tests/XRGrabLogicTest.cc)
    target_include_directories(XRGrabLogicTest PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    add_test(NAME XRGrabLogicTest COMMAND XRGrabLogicTest)

    add_executable(XRObjectGrabTest tests/XRObjectGrabTest.cc)
    target_include_directories(XRObjectGrabTest PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(XRObjectGrabTest PRIVATE gz-math7::gz-math7)
    add_test(NAME XRObjectGrabTest COMMAND XRObjectGrabTest)

    add_executable(XRLocomotionTest tests/XRLocomotionTest.cc)
    target_include_directories(XRLocomotionTest PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(XRLocomotionTest PRIVATE gz-math7::gz-math7)
    add_test(NAME XRLocomotionTest COMMAND XRLocomotionTest)

    add_executable(XRWorldBridgeTest
        tests/XRWorldBridgeTest.cc
        src/XRWorldBridge.cc
    )
    target_include_directories(XRWorldBridgeTest PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(XRWorldBridgeTest PRIVATE
        gz-transport13::gz-transport13
        gz-msgs10::gz-msgs10
        gz-math7::gz-math7
    )
    add_test(NAME XRWorldBridgeTest COMMAND XRWorldBridgeTest)
    set_tests_properties(XRWorldBridgeTest PROPERTIES
        ENVIRONMENT "GZ_PARTITION=xr_world_bridge_test"
        TIMEOUT 30
    )

    add_executable(XRInteractionManagerTest
        tests/XRInteractionManagerTest.cc
        src/XRControllerRenderer.cc
        src/XRInteractionManager.cc
    )
    target_include_directories(XRInteractionManagerTest PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(XRInteractionManagerTest PRIVATE
        gz-rendering8::gz-rendering8
        OpenXR::openxr_loader
        X11::X11
    )
    add_test(NAME XRInteractionManagerTest COMMAND XRInteractionManagerTest)
    set_tests_properties(XRInteractionManagerTest PROPERTIES
        SKIP_RETURN_CODE 77
        TIMEOUT 60
    )

    add_executable(XRControlsTest tests/XRControlsTest.cc src/XRControls.cc)
    target_include_directories(XRControlsTest PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(XRControlsTest PRIVATE OpenXR::openxr_loader)
    target_compile_definitions(XRControlsTest PRIVATE
        CONTROLS_CONF="${CMAKE_CURRENT_SOURCE_DIR}/config/controls.conf")
    add_test(NAME XRControlsTest COMMAND XRControlsTest)

    add_executable(VRGrabSystemTest tests/VRGrabSystemTest.cc)
    target_link_libraries(VRGrabSystemTest PRIVATE
        gz-sim8::gz-sim8
        gz-transport13::gz-transport13
        gz-msgs10::gz-msgs10
        gz-math7::gz-math7
    )
    target_compile_definitions(VRGrabSystemTest PRIVATE
        WORLD_FILE="${CMAKE_CURRENT_SOURCE_DIR}/tests/vr_grab_test.sdf")
    add_dependencies(VRGrabSystemTest VRGrab)
    add_test(NAME VRGrabSystemTest COMMAND VRGrabSystemTest)
    set_tests_properties(VRGrabSystemTest PROPERTIES
        ENVIRONMENT "GZ_SIM_SYSTEM_PLUGIN_PATH=$<TARGET_FILE_DIR:VRGrab>;GZ_PARTITION=vr_grab_test"
        TIMEOUT 120
    )

    add_executable(TelemetryTest
        tests/TelemetryTest.cc
        src/RobotTelemetrySource.cc
        src/SystemTelemetry.cc
    )
    target_include_directories(TelemetryTest PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(TelemetryTest PRIVATE ${CMAKE_DL_LIBS})
    add_test(NAME TelemetryTest COMMAND TelemetryTest)

    add_executable(DashboardRendererTest
        tests/DashboardRendererTest.cc
        src/DashboardRenderer.cc
        src/RobotTelemetrySource.cc
    )
    target_include_directories(DashboardRendererTest PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(DashboardRendererTest PRIVATE Qt5::Gui)
    add_test(NAME DashboardRendererTest COMMAND DashboardRendererTest)
    set_tests_properties(DashboardRendererTest PROPERTIES
        ENVIRONMENT "DASHBOARD_PNG_DIR=${CMAKE_BINARY_DIR}"
    )
endif()
