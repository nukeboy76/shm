# SDL_GPU Mandelbrot renderer

Add `include/fractal_renderer.h`, `src/visualizer/fractal_renderer.c`, and `shaders/mandelbrot.comp` to the corresponding project directories. Uses the existing `shared_message.h` (`SHM_message`, `SHM_point`). No changes to the IPC or math modules are required.

Compile GLSL: `glslangValidator -V shaders/mandelbrot.comp -o shaders/mandelbrot.spv` (Arch package: `glslang`). Add `src/visualizer/fractal_renderer.c` to the visualizer target and use the existing SDL3 linkage and include flags (`-Iinclude`).

After SDL_ClaimWindowForGPUDevice succeeds and after the message is received, initialize a new zeroed renderer exactly once:

```c
FractalRenderer renderer = {0};
if (!fractal_renderer_init(&renderer, gpu_device, local,
                           WIDTH, HEIGHT, 0.004f, 1000,
                           "shaders/mandelbrot.spv")) {
    fprintf(stderr, "Fractal renderer: %s\n", SDL_GetError());
    return 1;
}
```

Replace the existing `if (gpu_texture) { ... render pass ... }` block with:

```c
if (gpu_texture) {
    fractal_renderer_draw(&renderer, gpu_command_buffer, gpu_texture, width, height);
}
```

Call `fractal_renderer_destroy(&renderer)` before destroying the GPU device (including error exits after successful initialization, or use a GNU cleanup attribute on `renderer`). The function submits GPU commands during initialization and releases temporary resources through SDL's deferred release mechanism. The received local message may be freed after initialization returns successfully if no longer used.

The output is computed once, centered on the reference point used to generate the orbit. Scale is complex units per pixel. The image is stretched to fit the window on resize. Black denotes points that did not escape within the iteration limit, magenta denotes NaN. No rebasing, dynamic zoom, or glitch correction is included. FP32 limits apply. Source was reviewed against SDL3 API docs; no SDL3 headers or GLSL compiler were available in the authoring environment, so this is not a build- or runtime-tested release.
