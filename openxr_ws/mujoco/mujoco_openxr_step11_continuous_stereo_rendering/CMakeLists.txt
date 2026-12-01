cmake_minimum_required(VERSION 3.16)

project(MujocoOpenXR LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

find_package(mujoco 4.0 REQUIRED)
find_package(glfw3 REQUIRED)
find_package(OpenXR REQUIRED)
find_package(OpenGL REQUIRED)
find_package(X11 REQUIRED)

add_executable(MujocoOpenXR
    src/main.cc
    src/MujocoOpenXR.cc
    src/XRRuntime.cc
    src/XRCamera.cc
    src/TextureValidation.cc
    src/TextureBlit.cc
    src/QuestCalibration.cc
)

target_include_directories(MujocoOpenXR PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(MujocoOpenXR PRIVATE
    mujoco::mujoco
    glfw
    OpenXR::openxr_loader
    OpenGL::GL
    OpenGL::GLX
    X11::X11
)

target_link_options(MujocoOpenXR PRIVATE
    "-Wl,--no-undefined"
)

set_target_properties(MujocoOpenXR PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)

add_executable(TextureRenderingDiagnostic
    src/TextureRenderingDiagnostic.cc
    src/XRCamera.cc
    src/TextureValidation.cc
    src/TextureBlit.cc
)
target_include_directories(TextureRenderingDiagnostic PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(TextureRenderingDiagnostic PRIVATE
    mujoco::mujoco
    glfw
    OpenGL::GL
    OpenGL::GLX
    X11::X11
)
set_target_properties(TextureRenderingDiagnostic PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)

include(CTest)
if(BUILD_TESTING)
    add_test(NAME TextureRenderingDiagnostic
        COMMAND TextureRenderingDiagnostic
            "${CMAKE_CURRENT_SOURCE_DIR}/models/diagnostic_scene.xml"
    )
    set_tests_properties(TextureRenderingDiagnostic PROPERTIES
        SKIP_RETURN_CODE 77
    )

    add_executable(QuestCalibrationTest
        tests/QuestCalibrationTest.cc
        src/QuestCalibration.cc
    )
    target_include_directories(QuestCalibrationTest PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    add_test(NAME QuestCalibrationTest COMMAND QuestCalibrationTest)
    # Two real 10-second holds + margin.
    set_tests_properties(QuestCalibrationTest PROPERTIES TIMEOUT 30)
endif()

file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/models
    DESTINATION ${CMAKE_BINARY_DIR}
)
