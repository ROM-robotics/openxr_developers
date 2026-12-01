#include "XRCamera.hh"

#include <cstdio>
#include <cstring>
#include <iostream>

#include <GLFW/glfw3.h>
#include <mujoco/mujoco.h>

namespace
{
bool CheckCenterPixel(
    const std::vector<unsigned char> &pixels,
    std::uint32_t width,
    std::uint32_t height,
    const char *label)
{
    if (pixels.size() < static_cast<std::size_t>(width) * height * 3)
    {
        std::cerr << "[TextureDiagnostic] Invalid captured image for "
                  << label << std::endl;
        return false;
    }

    const std::size_t offset =
        (static_cast<std::size_t>(width) * (height / 2) + width / 2) * 3;
    const unsigned char r = pixels[offset + 0];
    const unsigned char g = pixels[offset + 1];
    const unsigned char b = pixels[offset + 2];

    // diagnostic_box rgba "0.05 0.05 0.9 1" ကို မျှော်လင့်ထားသည်
    // (blue channel မြင့်၊ red/green နိမ့်)။
    if (b < 100 || r > 120)
    {
        std::cerr << "[TextureDiagnostic] Unexpected center pixel for "
                  << label << " (r=" << static_cast<int>(r)
                  << " g=" << static_cast<int>(g)
                  << " b=" << static_cast<int>(b) << ")" << std::endl;
        return false;
    }
    return true;
}
}  // namespace

int main(
    int argc,
    char **argv)
{
    const char *modelPath =
        (argc > 1) ? argv[1] : "models/diagnostic_scene.xml";

    char error[1024] = "";
    mjModel *model = mj_loadXML(modelPath, nullptr, error, sizeof(error));
    if (!model)
    {
        std::fprintf(stderr, "[TextureDiagnostic] mj_loadXML failed: %s\n",
            error);
        return 1;
    }
    mjData *data = mj_makeData(model);
    mj_forward(model, data);

    if (!glfwInit())
    {
        std::cerr << "[TextureDiagnostic] glfwInit failed" << std::endl;
        mj_deleteData(data);
        mj_deleteModel(model);
        return 77;
    }

    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    GLFWwindow *window = glfwCreateWindow(
        64, 64, "TextureRenderingDiagnostic", nullptr, nullptr);
    if (!window)
    {
        std::cerr << "[TextureDiagnostic] An accessible display is required"
                  << std::endl;
        glfwTerminate();
        mj_deleteData(data);
        mj_deleteModel(model);
        return 77;
    }
    glfwMakeContextCurrent(window);

    mjvOption option;
    mjv_defaultOption(&option);

    mjvScene scene;
    mjv_defaultScene(&scene);
    mjv_makeScene(model, &scene, 2000);

    mjrContext context;
    mjr_defaultContext(&context);
    mjr_makeContext(model, &context, mjFONTSCALE_150);

    XRCamera camera;
    bool success = camera.FindScene(model) &&
        camera.CreateStereoCameras() &&
        camera.RenderStereo(model, data, &option, &scene, &context);

    if (success)
    {
        std::cout << "[TextureDiagnostic] Left texture ID: "
                  << camera.LeftTexture() << " | Right texture ID: "
                  << camera.RightTexture() << std::endl;

        if (!camera.LeftTexture() || !camera.RightTexture() ||
            camera.LeftTexture() == camera.RightTexture())
        {
            std::cerr << "[TextureDiagnostic] Invalid stereo texture IDs"
                      << std::endl;
            success = false;
        }
    }

    if (success &&
        !CheckCenterPixel(
            camera.LeftPixels(), XRCamera::kWidth, XRCamera::kHeight,
            "left"))
    {
        success = false;
    }
    if (success &&
        !CheckCenterPixel(
            camera.RightPixels(), XRCamera::kWidth, XRCamera::kHeight,
            "right"))
    {
        success = false;
    }
    if (success && camera.LeftPixels() == camera.RightPixels())
    {
        std::cerr << "[TextureDiagnostic] Left/Right images are identical; "
                     "eye offset not applied" << std::endl;
        success = false;
    }

    camera.Reset();
    mjv_freeScene(&scene);
    mjr_freeContext(&context);
    mj_deleteData(data);
    mj_deleteModel(model);
    glfwDestroyWindow(window);
    glfwTerminate();

    if (!success)
    {
        return 1;
    }

    std::cout << "[TextureDiagnostic] Stereo texture rendering verified"
              << std::endl;
    return 0;
}
