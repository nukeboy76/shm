#include <SDL3/SDL.h>
#include <SDL3/SDL_pixels.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <unistd.h>

typedef struct {
    SDL_GPUDevice *gpu;
    SDL_Window *window;
} GPUWindow;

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

static void cleanup_gpu_window(GPUWindow *resource) {
    if (resource->gpu && resource->window) {
        SDL_ReleaseWindowFromGPUDevice(
            resource->gpu,
            resource->window
        );
    }
}

typedef struct {
    SDL_FColor window_color;
} App;

const SDL_FColor red_color = {
    .r = 1.,
    .a = 1.,
};
const SDL_FColor green_color = {
    .g = 1.,
    .a = 1.,
};
const SDL_FColor blue_color = {
    .b = 1.,
    .a = 1.,
};

const key_t key = 1337;

int main() {
    int shm_id = shmget(key, 1 * sizeof(SDL_FColor), IPC_CREAT | 0666);
    printf("visualizer: Shared memory id: %d\n", shm_id);

    SDL_FColor *color_mem = shmat(shm_id, 0, 0);
    printf("visualizer: Current color (RGBA):    %f    %f    %f    %f\n", color_mem->r, color_mem->g, color_mem->b, color_mem->a);

    // sdl init
    bool initialized __attribute__((cleanup(cleanup_sdl))) = SDL_Init(SDL_INIT_VIDEO);
    if (!initialized) {
        printf("SDL init error: %s", SDL_GetError());
        return 1;
    }

    // window and gpu init and pairing

    SDL_Window *window __attribute__((cleanup(cleanup_window)))= SDL_CreateWindow("Fractal Visualizer", 800, 600, SDL_WINDOW_RESIZABLE);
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
    GPUWindow gpu_window __attribute__((cleanup(cleanup_gpu_window))) = {
        .gpu = gpu_device,
        .window = window,
    };


    printf("GPU backend: %s\n", SDL_GetGPUDeviceDriver(gpu_device));

    // main loop

    App app = {
        .window_color = *color_mem,
    };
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
            } else if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_1) {
                app.window_color = red_color;
            } else if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_2) {
                app.window_color = green_color;
            } else if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_3) {
                app.window_color = blue_color;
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
            SDL_GPUColorTargetInfo gpu_color_target_info = {
                .texture = gpu_texture,
                .clear_color = *color_mem,
                .load_op = SDL_GPU_LOADOP_CLEAR,
                .store_op = SDL_GPU_STOREOP_STORE
            };
            SDL_GPURenderPass *render_pass = SDL_BeginGPURenderPass(gpu_command_buffer, &gpu_color_target_info, 1, NULL);
            if (render_pass != NULL)
                SDL_EndGPURenderPass(render_pass);
        }

        if (!SDL_SubmitGPUCommandBuffer(gpu_command_buffer)) {
            printf("SDL submit gpu command error: %s", SDL_GetError());
        }
    }

    // release resources via __attribute__
    shmdt(color_mem);
    return 0;
}
