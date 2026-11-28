#ifndef FRACTAL_RENDERER_H
#define FRACTAL_RENDERER_H

#include <SDL3/SDL.h>

#include "shared_message.h"

typedef struct {
    SDL_GPUDevice *device;
    SDL_GPUTexture *texture;
    Uint32 width;
    Uint32 height;
} FractalRenderer;

bool fractal_renderer_init(
    FractalRenderer *renderer,
    SDL_GPUDevice *device,
    const SHM_message *message,
    Uint32 width,
    Uint32 height,
    float scale,
    Uint32 max_iterations,
    const char *shader_path
);

void fractal_renderer_draw(
    const FractalRenderer *renderer,
    SDL_GPUCommandBuffer *commands,
    SDL_GPUTexture *target,
    Uint32 width,
    Uint32 height
);

void fractal_renderer_destroy(FractalRenderer *renderer);

#endif
