#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/types.h>

#include <SDL3/SDL.h>

#include "fractal_renderer.h"
#include "mandelbrot_math.h"
#include "shared_message.h"

#define WIDTH 800
#define HEIGHT 600
#define ZOOM_FACTOR 1.2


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
        SDL_ReleaseWindowFromGPUDevice(app->gpu, app->window);
    }
}

static void cleanup_shared(SHM_shared_message **shared) {
    if (*shared && *shared != (void *)-1) {
        (*shared)->request.kind = SHM_TYPE_STOP;
        sem_post(&(*shared)->request_ready);
        shmdt(*shared);
    }
}

static void cleanup_message(SHM_message **message) {
    free(*message);
}

static void cleanup_center(mpc_t *center) {
    mpc_clear(*center);
}

const key_t key = 1337;

static SHM_shared_message *attach_shared(void) {
    for (int attempt = 0; attempt < 500; ++attempt) {
        int shm_id = shmget(key, sizeof(SHM_shared_message) + CALC_DEPTH * sizeof(SHM_point), 0666);
        if (shm_id >= 0) {
            SHM_shared_message *shared = shmat(shm_id, 0, 0);
            if (shared == (void *)-1) return NULL;

            for (int wait = 0; wait < 500; ++wait) {
                if (atomic_load_explicit(&shared->initialized, memory_order_acquire)) {
                    return shared;
                }
                SDL_Delay(10);
            }
            shmdt(shared);
            errno = ETIMEDOUT;
            return NULL;
        }
        if (errno != ENOENT) return NULL;
        SDL_Delay(10);
    }
    errno = ETIMEDOUT;
    return NULL;
}

static uint32_t iteration_limit(double scale) {
    double depth = fmax(0.0, log2(0.004 / scale));
    return (uint32_t)fmin(CALC_DEPTH - 1, INITIAL_ITERATIONS + 12.0 * depth);
}

static bool request_orbit(SHM_shared_message *shared, SHM_message *local, mpc_t center, uint32_t iterations) {
    SHM_request *request = &shared->request;
    int x = mpfr_snprintf(request->x, sizeof(request->x), "%.330Re", mpc_realref(center));
    int y = mpfr_snprintf(request->y, sizeof(request->y), "%.330Re", mpc_imagref(center));
    if (x < 0 || y < 0 || (size_t)x >= sizeof(request->x) || (size_t)y >= sizeof(request->y)) return false;

    request->kind = SHM_TYPE_DATA;
    request->count = iterations + 1;
    if (sem_post(&shared->request_ready) == -1) return false;
    return SHM_recv(local, shared, CALC_DEPTH) == SHM_TYPE_DATA;
}

static bool pixel_ratio(SDL_Window *window, double *rx, double *ry, int *width, int *height) {
    int logical_width, logical_height;
    if (!SDL_GetWindowSize(window, &logical_width, &logical_height) ||
        !SDL_GetWindowSizeInPixels(window, width, height) ||
        logical_width <= 0 || logical_height <= 0 || *width <= 0 || *height <= 0) return false;

    *rx = (double)*width / logical_width;
    *ry = (double)*height / logical_height;
    return true;
}

static void move_center(mpc_t center, double x, double y) {
    mpfr_add_d(mpc_realref(center), mpc_realref(center), x, MPFR_RNDN);
    mpfr_add_d(mpc_imagref(center), mpc_imagref(center), y, MPFR_RNDN);
}

static double minimum_scale(mpc_t center) {
    mpfr_exp_t exponent = 0;
    if (!mpfr_zero_p(mpc_realref(center))) exponent = mpfr_get_exp(mpc_realref(center));
    if (!mpfr_zero_p(mpc_imagref(center))) {
        mpfr_exp_t y = mpfr_get_exp(mpc_imagref(center));
        if (y > exponent) exponent = y;
    }
    if (exponent < 0) exponent = 0;
    return ldexp(1.0, (int)exponent - PRECISION + 32);
}

int main() {
    SHM_shared_message *shared __attribute__((cleanup(cleanup_shared))) = attach_shared();
    if (!shared) {
        perror("visualizer: shared memory");
        return 1;
    }

    SHM_message *local __attribute__((cleanup(cleanup_message))) = SHM_local_message_init(CALC_DEPTH);
    if (!local || SHM_recv(local, shared, CALC_DEPTH) != SHM_TYPE_DATA) {
        fprintf(stderr, "Failed to receive reference orbit\n");
        return 1;
    }

    printf("Count: %u\n", local->count);
    printf("Reference point: %f %f\n", local->ref_point.x, local->ref_point.y);

    bool initialized __attribute__((cleanup(cleanup_sdl))) = SDL_Init(SDL_INIT_VIDEO);
    if (!initialized) {
        fprintf(stderr, "SDL init error: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window *window __attribute__((cleanup(cleanup_window))) = SDL_CreateWindow("Fractal Visualizer", WIDTH, HEIGHT, SDL_WINDOW_RESIZABLE);
    if (window == NULL) {
        fprintf(stderr, "SDL create window error: %s\n", SDL_GetError());
        return 1;
    }

    SDL_GPUDevice *gpu_device __attribute__((cleanup(cleanup_gpu))) = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, true, "vulkan");
    if (gpu_device == NULL) {
        fprintf(stderr, "SDL create gpu device error: %s\n", SDL_GetError());
        return 1;
    }

    if (!SDL_ClaimWindowForGPUDevice(gpu_device, window)) {
        fprintf(stderr, "SDL claim window for gpu device error: %s\n", SDL_GetError());
        return 1;
    }
    App app __attribute__((cleanup(cleanup_app))) = {
        .gpu = gpu_device,
        .window = window,
    };

    printf("GPU backend: %s\n", SDL_GetGPUDeviceDriver(gpu_device));

    FractalRenderer renderer __attribute__((cleanup(fractal_renderer_destroy))) = {0};
    if (!fractal_renderer_init(&renderer, gpu_device, CALC_DEPTH, "shaders/mandelbrot.spv")) {
        fprintf(stderr, "%s\n", SDL_GetError());
        return 1;
    }

    mpc_t center __attribute__((cleanup(cleanup_center)));
    mpc_init2(center, PRECISION);
    mpc_set_str(center, REF_POINT, 10, MPC_RNDNN);
    double scale = 0.004;
    uint32_t max_iterations = INITIAL_ITERATIONS;
    Uint32 width = WIDTH, height = HEIGHT;
    bool dirty = true;
    bool run = true;
    SDL_Event event;

    while (run) {
        bool camera_changed = false;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT || (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE)) {
                run = false;
                printf("Exit\n");
            } else if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_SPACE) {
                printf("Window: %u, %u\n", width, height);
            } else if (event.type == SDL_EVENT_MOUSE_MOTION &&
                       (event.motion.state & (SDL_BUTTON_LMASK | SDL_BUTTON_MMASK))) {
                double rx, ry;
                int pixel_width, pixel_height;
                if (pixel_ratio(window, &rx, &ry, &pixel_width, &pixel_height) &&
                    (event.motion.xrel != 0 || event.motion.yrel != 0)) {
                    move_center(center, -event.motion.xrel * rx * scale, event.motion.yrel * ry * scale);
                    camera_changed = true;
                }
            } else if (event.type == SDL_EVENT_MOUSE_WHEEL) {
                double rx, ry;
                int pixel_width, pixel_height;
                if (!pixel_ratio(window, &rx, &ry, &pixel_width, &pixel_height)) continue;

                double steps = event.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -event.wheel.y : event.wheel.y;
                if (!isfinite(steps) || steps == 0.0) continue;
                double next_scale = fmin(0x1p20, fmax(minimum_scale(center), scale * pow(ZOOM_FACTOR, -steps)));
                if (next_scale == scale) continue;

                double x = event.wheel.mouse_x * rx - pixel_width * 0.5;
                double y = pixel_height * 0.5 - event.wheel.mouse_y * ry;
                move_center(center, x * (scale - next_scale), y * (scale - next_scale));
                scale = next_scale;
                camera_changed = true;
            }
        }

        if (!run) break;

        if (camera_changed) {
            max_iterations = iteration_limit(scale);
            if (!request_orbit(shared, local, center, max_iterations)) {
                fprintf(stderr, "Failed to update reference orbit\n");
                return 1;
            }
            dirty = true;
        }

        SDL_GPUCommandBuffer *gpu_command_buffer = SDL_AcquireGPUCommandBuffer(gpu_device);
        if (!gpu_command_buffer) {
            fprintf(stderr, "SDL create gpu command buffer error: %s\n", SDL_GetError());
            return 1;
        }

        SDL_GPUTexture *gpu_texture = NULL;
        if (!SDL_WaitAndAcquireGPUSwapchainTexture(gpu_command_buffer, window, &gpu_texture, &width, &height)) {
            SDL_CancelGPUCommandBuffer(gpu_command_buffer);
            continue;
        }

        if (gpu_texture) {
            if (dirty || renderer.width != width || renderer.height != height) {
                if (!fractal_renderer_update(&renderer, gpu_command_buffer, local, width, height, scale, max_iterations)) {
                    fprintf(stderr, "Fractal update error: %s\n", SDL_GetError());
                    SDL_SubmitGPUCommandBuffer(gpu_command_buffer);
                    return 1;
                }
                dirty = false;
            }

            fractal_renderer_draw(&renderer, gpu_command_buffer, gpu_texture, width, height);
        }

        if (!SDL_SubmitGPUCommandBuffer(gpu_command_buffer)) {
            fprintf(stderr, "SDL submit gpu command error: %s\n", SDL_GetError());
            dirty = true;
        }
    }

    return 0;
}
