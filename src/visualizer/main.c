#include <SDL3/SDL.h>
#include <SDL3/SDL_pixels.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <unistd.h>

#include "shared_message.h"
#include "mandelbrot_math.h"
#include "fractal_renderer.h"


#define WIDTH 800
#define HEIGHT 600


typedef struct {
    SDL_GPUDevice *gpu;
    SDL_Window *window;
} App;

static void cleanup_sdl(bool *initialized) {
    if (*initialized) {
        SDL_Quit();
    }
}

static void cleanup_window(SDL_Window **window) {
    if (*window) {
        SDL_DestroyWindow(*window);
    }
}

static void cleanup_gpu(SDL_GPUDevice **gpu) {
    if (*gpu) {
        SDL_DestroyGPUDevice(*gpu);
    }
}

static void cleanup_app(App *app) {
    if (app->gpu && app->window) {
        SDL_ReleaseWindowFromGPUDevice(
            app->gpu,
            app->window
        );
    }
}

const key_t key = 1337;

int main() {
    int shm_id = shmget(key, sizeof(SHM_shared_message) + CALC_DEPTH * sizeof(SHM_point), 0666);
    printf("visualizer: Shared memory id: %d\n", shm_id);

    SHM_shared_message *shared = shmat(shm_id, 0, 0);
    SHM_shared_message_print_info(shared);

    SHM_message *local = SHM_local_message_init(CALC_DEPTH);

    int result = SHM_recv(local, shared);
    printf("SHM_recv result: %d\n", result);

    printf("Count: %u\n", local->count);
    printf("Reference point: %f %f\n",
           local->ref_point.x,
           local->ref_point.y);

    for (int i = 0; i < 6; i++) {
        printf("Z[%d]: %f %f\n",
               i,
               local->ref_orbit[i].x,
               local->ref_orbit[i].y);
    }

    // sdl init
    bool initialized __attribute__((cleanup(cleanup_sdl))) = SDL_Init(SDL_INIT_VIDEO);
    if (!initialized) {
        printf("SDL init error: %s", SDL_GetError());
        return 1;
    }

    // window and gpu init and pairing

    SDL_Window *window __attribute__((cleanup(cleanup_window)))= SDL_CreateWindow("Fractal Visualizer", WIDTH, HEIGHT, SDL_WINDOW_RESIZABLE);
    if (window == NULL) {
        printf("SDL create window error: %s", SDL_GetError());
        return 1;
    }

    SDL_GPUDevice *gpu_device __attribute__((cleanup(cleanup_gpu)))= SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, true, "vulkan");
    if (gpu_device == NULL) {
        printf("SDL create gpu device error: %s", SDL_GetError());
        return 1;
    }

    if (!SDL_ClaimWindowForGPUDevice(gpu_device, window)) {
        printf("SDL claim window for gpu device error: %s", SDL_GetError());
        return 1;
    }
    App app __attribute__((cleanup(cleanup_app))) = {
        .gpu = gpu_device,
        .window = window,
    };

    printf("GPU backend: %s\n", SDL_GetGPUDeviceDriver(gpu_device));

    FractalRenderer renderer
        __attribute__((cleanup(fractal_renderer_destroy))) = {0};

    if (!fractal_renderer_init(
            &renderer,
            gpu_device,
            local,
            WIDTH,
            HEIGHT,
            0.004f,
            1000,
            "shaders/mandelbrot.spv"
        )) {
        fprintf(stderr, "%s\n", SDL_GetError());
        return 1;
    }

    // main loop

    Uint32 width, height;
    bool run = true;
    SDL_Event event;
    while (run) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT || (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE)) {
                run = false;
                printf("Exit\n");
            } else if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_SPACE) {
                printf("Window: %d, %d", width, height);
            }
        }

        // rendering process
        SDL_GPUCommandBuffer *gpu_command_buffer = SDL_AcquireGPUCommandBuffer(gpu_device);
        if (gpu_command_buffer == NULL) {
            printf("SDL create gpu command buffer error: %s", SDL_GetError());
            return 1;
        }

        SDL_GPUTexture *gpu_texture = NULL;

        if (!SDL_WaitAndAcquireGPUSwapchainTexture(gpu_command_buffer, window, &gpu_texture, &width, &height)) {
            SDL_CancelGPUCommandBuffer(gpu_command_buffer);
            continue;
        }

        if (gpu_texture) {
            fractal_renderer_draw(
                &renderer,
                gpu_command_buffer,
                gpu_texture,
                width,
                height
            );
        }

        if (!SDL_SubmitGPUCommandBuffer(gpu_command_buffer)) {
            printf("SDL submit gpu command error: %s", SDL_GetError());
        }
    }

    free(local);

    // release resources via __attribute__
    shmdt(shared);
    return 0;
}
