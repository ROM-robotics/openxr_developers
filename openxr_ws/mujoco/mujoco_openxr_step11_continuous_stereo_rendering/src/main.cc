#include <cstdio>
#include <cstring>
#include <string>

#include <GLFW/glfw3.h>
#include <mujoco/mujoco.h>

#include "MujocoOpenXR.hh"

namespace
{
mjModel *model = nullptr;
mjData *data = nullptr;

mjvCamera camera;
mjvOption option;
mjvScene scene;
mjrContext context;

MujocoOpenXR app;

void KeyCallback(
    GLFWwindow *window,
    int key,
    int /*scancode*/,
    int action,
    int /*mods*/)
{
    if (action != GLFW_PRESS)
    {
        return;
    }

    switch (key)
    {
        case GLFW_KEY_C:
            app.CheckRuntime();
            break;
        case GLFW_KEY_S:
            app.StartVR();
            break;
        case GLFW_KEY_X:
            app.StopVR();
            break;
        case GLFW_KEY_T:
            app.TestStereoRendering();
            break;
        case GLFW_KEY_Y:
            app.StartContinuousTest();
            break;
        case GLFW_KEY_U:
            app.StopContinuousTest();
            break;
        case GLFW_KEY_R:
            app.RecenterVR();
            break;
        case GLFW_KEY_A:
            app.CalibirateQuest();
            break;
        case GLFW_KEY_SPACE:
            app.CalibrationReady();
            break;
        case GLFW_KEY_BACKSPACE:
            app.CalibrationCancel();
            break;
        case GLFW_KEY_ESCAPE:
            glfwSetWindowShouldClose(window, GLFW_TRUE);
            break;
        default:
            break;
    }
}
}  // namespace

int main(
    int argc,
    char **argv)
{
    const char *modelPath =
        (argc > 1) ? argv[1] : "models/shapes.xml";

    char error[1024] = "";
    model = mj_loadXML(modelPath, nullptr, error, sizeof(error));
    if (!model)
    {
        std::fprintf(stderr, "[MujocoOpenXR] mj_loadXML failed: %s\n",
            error);
        return 1;
    }

    data = mj_makeData(model);
    app.SetModel(model);

    if (!glfwInit())
    {
        std::fprintf(stderr, "[MujocoOpenXR] glfwInit failed\n");
        return 1;
    }

    GLFWwindow *window = glfwCreateWindow(
        1200, 900,
        "MujocoOpenXR - step11_continuous_stereo_rendering "
        "(C=check, S=start, X=stop, T=test stereo, Y=start continuous, "
        "U=stop continuous, R=recenter, A=auto calibrate, SPACE=ready, "
        "BACKSPACE=cancel calibration)",
        nullptr, nullptr);

    if (!window)
    {
        std::fprintf(stderr, "[MujocoOpenXR] glfwCreateWindow failed\n");
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glfwSetKeyCallback(window, KeyCallback);

    mjv_defaultCamera(&camera);
    mjv_defaultOption(&option);
    mjv_defaultScene(&scene);
    mjr_defaultContext(&context);

    mjv_makeScene(model, &scene, 2000);
    mjr_makeContext(model, &context, mjFONTSCALE_150);

    camera.distance = 3.0;
    camera.azimuth = 90.0;
    camera.elevation = -20.0;

    std::printf(
        "[MujocoOpenXR] Keys: C=Check OpenXR Runtime, "
        "S=Start VR Session, X=Stop VR Session, "
        "T=Test Stereo Rendering, Y=Start Continuous Test, "
        "U=Stop Continuous Test, R=Recenter VR, A=Start Auto Calibration, "
        "SPACE=Calibration Ready, BACKSPACE=Cancel Calibration, ESC=Quit\n");

    while (!glfwWindowShouldClose(window))
    {
        const mjtNum simStart = data->time;
        while (data->time - simStart < 1.0 / 60.0)
        {
            mj_step(model, data);
        }

        int width = 0;
        int height = 0;
        glfwGetFramebufferSize(window, &width, &height);
        const mjrRect viewport{0, 0, width, height};

        mjv_updateScene(
            model, data, &option, nullptr, &camera, mjCAT_ALL, &scene);
        mjr_render(viewport, &scene, &context);

        // Gazebo render event filter ကို အစားထိုးသော frame hook —
        // OpenXR request များကို frame တိုင်း ကိုင်တွယ်သည်။ XRCamera
        // ၏ offscreen eye render များက mjr_setBuffer ကို OFFSCREEN သို့
        // ပြောင်းထားနိုင်သဖြင့် overlay/WINDOW buffer ကို ပြန်ထားရသည်။
        app.OnRender(data, &option, &scene, &context);
        mjr_setBuffer(mjFB_WINDOW, &context);

        mjr_overlay(
            mjFONT_NORMAL, mjGRID_TOPLEFT, viewport,
            app.Status().c_str(), nullptr, &context);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    mjv_freeScene(&scene);
    mjr_freeContext(&context);

    mj_deleteData(data);
    mj_deleteModel(model);

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
