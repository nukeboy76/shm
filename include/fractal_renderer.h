#ifndef FRACTAL_RENDERER_H
#define FRACTAL_RENDERER_H

#include <SDL3/SDL.h>

#include "shared_message.h"

typedef struct {
    SDL_GPUDevice *device;
    SDL_GPUTexture *texture;
    SDL_GPUBuffer *orbit;
    SDL_GPUTransferBuffer *transfer;
    SDL_GPUComputePipeline *pipeline;
    Uint32 orbit_capacity;
    Uint32 width;
    Uint32 height;
} FractalRenderer;

bool fractal_renderer_init(
    FractalRenderer *renderer,
    SDL_GPUDevice *device,
    Uint32 orbit_capacity,
    const char *shader_path
);

bool fractal_renderer_update(
    FractalRenderer *renderer,
    SDL_GPUCommandBuffer *commands,
    const SHM_message *message,
    Uint32 width,
    Uint32 height,
    double scale,
    Uint32 max_iterations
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
