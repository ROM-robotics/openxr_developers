- Mujoco 4.0.0 or 4.0.1 သုံးပါ။

## $\color{red}{\text{Project များ}}$

gz-harmonic series ([openxr_ws/gz-harmonic](../gz-harmonic)) ၏ step01-11 incremental tutorial ကို MuJoCo + GLFW + OpenXR ဖြင့် ပြန်ရေးထားသည်။ Setup နှင့် step တစ်ခုစီ၏ အသေးစိတ် မှတ်တမ်းကို [readme/mujoco/](../../readme/mujoco) တွင် ကြည့်ပါ။

- [readme/mujoco/00_mujoco_openxr_setup.md](../../readme/mujoco/00_mujoco_openxr_setup.md) — MuJoCo/GLFW/OpenXR dependency setup
- [mujoco_openxr_step01](./mujoco_openxr_step01) — [OpenXR runtime check + VR session start/stop](../../readme/mujoco/01_start_mujoco_openxr_project.md)
- [mujoco_openxr_step02_rendering](./mujoco_openxr_step02_rendering) — [scene/camera discovery + view inspection](../../readme/mujoco/02_rendering.md)
- [mujoco_openxr_step03_create_swapchain](./mujoco_openxr_step03_create_swapchain) — [stereo swapchain ဖန်တီးခြင်း](../../readme/mujoco/03_create_swapchain.md)
- [mujoco_openxr_step04_swapchainImageAcquire](./mujoco_openxr_step04_swapchainImageAcquire) — [swapchain image acquire/wait/release](../../readme/mujoco/04_swapchain_image_acquire.md)
- [mujoco_openxr_step05_texture_rendering](./mujoco_openxr_step05_texture_rendering) — [offscreen stereo texture rendering diagnostic](../../readme/mujoco/05_texture_rendering.md)
- [mujoco_openxr_step06_coordinated_stereo_rendering](./mujoco_openxr_step06_coordinated_stereo_rendering) — [GUI app ထဲ coordinated stereo render](../../readme/mujoco/06_coordinated_stereo_rendering.md)
- [mujoco_openxr_step07_openGL_texture_validation](./mujoco_openxr_step07_openGL_texture_validation) — [OpenGL eye texture validation](../../readme/mujoco/07_openGL_texture_validation.md)
- [mujoco_openxr_step08_texture_transfer](./mujoco_openxr_step08_texture_transfer) — [temporary framebuffer blit diagnostic](../../readme/mujoco/08_texture_transfer.md)
- [mujoco_openxr_step09_render_copy_to_openxr](./mujoco_openxr_step09_render_copy_to_openxr) — [eye texture ကို OpenXR swapchain သို့ copy](../../readme/mujoco/09_render_copy_to_openxr.md)
- [mujoco_openxr_step10_stereo_projection_layer_submission](./mujoco_openxr_step10_stereo_projection_layer_submission) — [stereo projection layer submission](../../readme/mujoco/10_stereo_projection_layer_submission.md)
- [mujoco_openxr_step11_continuous_stereo_rendering](./mujoco_openxr_step11_continuous_stereo_rendering) — [rate-limited continuous stereo rendering + mocap head tracking/Quest auto calibration](../../readme/mujoco/11_continuous_stereo_rendering.md)
