#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "fractal_renderer.h"

_Static_assert(sizeof(float) == 4, "float must be 32-bit");
_Static_assert(sizeof(SHM_point) == 8, "SHM_point must match GLSL vec2");
_Static_assert(offsetof(SHM_point, y) == 4, "Unexpected SHM_point layout");

typedef struct {
    float scale;
    Sint32 scale_exponent;
    Uint32 orbit_count;
    Uint32 max_iterations;
} FractalUniforms;

_Static_assert(sizeof(FractalUniforms) == 16, "Unexpected uniform layout");

void fractal_renderer_destroy(FractalRenderer *renderer) {
    if (renderer->texture) SDL_ReleaseGPUTexture(renderer->device, renderer->texture);
    if (renderer->pipeline) SDL_ReleaseGPUComputePipeline(renderer->device, renderer->pipeline);
    if (renderer->transfer) SDL_ReleaseGPUTransferBuffer(renderer->device, renderer->transfer);
    if (renderer->orbit) SDL_ReleaseGPUBuffer(renderer->device, renderer->orbit);

    *renderer = (FractalRenderer){0};
}

bool fractal_renderer_init(
    FractalRenderer *renderer,
    SDL_GPUDevice *device,
    Uint32 orbit_capacity,
    const char *shader_path
) {
    *renderer = (FractalRenderer){ .device = device };

    if (!device || orbit_capacity < 2 || orbit_capacity > UINT32_MAX / sizeof(SHM_point) || !shader_path) {
        return SDL_SetError("Invalid fractal renderer arguments");
    }

    Uint32 bytes = (Uint32)(orbit_capacity * sizeof(SHM_point));
    renderer->orbit = SDL_CreateGPUBuffer(device, &(SDL_GPUBufferCreateInfo){
        .usage = SDL_GPU_BUFFERUSAGE_COMPUTE_STORAGE_READ,
        .size = bytes,
    });
    if (!renderer->orbit) goto fail;

    renderer->transfer = SDL_CreateGPUTransferBuffer(device, &(SDL_GPUTransferBufferCreateInfo){
        .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
        .size = bytes,
    });
    if (!renderer->transfer) goto fail;

    size_t code_size = 0;
    void *code = SDL_LoadFile(shader_path, &code_size);
    if (!code) goto fail;

    renderer->pipeline = SDL_CreateGPUComputePipeline(device, &(SDL_GPUComputePipelineCreateInfo){
        .code_size = code_size,
        .code = code,
        .entrypoint = "main",
        .format = SDL_GPU_SHADERFORMAT_SPIRV,
        .num_readonly_storage_buffers = 1,
        .num_readwrite_storage_textures = 1,
        .num_uniform_buffers = 1,
        .threadcount_x = 8,
        .threadcount_y = 8,
        .threadcount_z = 1,
    });
    SDL_free(code);
    if (!renderer->pipeline) goto fail;

    renderer->orbit_capacity = orbit_capacity;
    return true;

fail:
    fractal_renderer_destroy(renderer);
    return false;
}

bool fractal_renderer_update(
    FractalRenderer *renderer,
    SDL_GPUCommandBuffer *commands,
    const SHM_message *message,
    Uint32 width,
    Uint32 height,
    double scale,
    Uint32 max_iterations
) {
    if (!message || message->count < 2 || message->count > renderer->orbit_capacity ||
        !width || !height || !isfinite(scale) || scale <= 0.0 || !max_iterations) {
        return SDL_SetError("Invalid fractal update arguments");
    }

    if (!renderer->texture || renderer->width != width || renderer->height != height) {
        SDL_GPUTexture *texture = SDL_CreateGPUTexture(renderer->device, &(SDL_GPUTextureCreateInfo){
            .type = SDL_GPU_TEXTURETYPE_2D,
            .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
            .usage = SDL_GPU_TEXTUREUSAGE_COMPUTE_STORAGE_WRITE | SDL_GPU_TEXTUREUSAGE_SAMPLER,
            .width = width,
            .height = height,
            .layer_count_or_depth = 1,
            .num_levels = 1,
            .sample_count = SDL_GPU_SAMPLECOUNT_1,
        });
        if (!texture) return false;
        if (renderer->texture) SDL_ReleaseGPUTexture(renderer->device, renderer->texture);
        renderer->texture = texture;
        renderer->width = width;
        renderer->height = height;
    }

    Uint32 bytes = (Uint32)(message->count * sizeof(SHM_point));
    void *mapped = SDL_MapGPUTransferBuffer(renderer->device, renderer->transfer, true);
    if (!mapped) return false;
    memcpy(mapped, message->ref_orbit, bytes);
    SDL_UnmapGPUTransferBuffer(renderer->device, renderer->transfer);

    SDL_GPUCopyPass *copy = SDL_BeginGPUCopyPass(commands);
    if (!copy) return false;
    SDL_UploadToGPUBuffer(copy,
        &(SDL_GPUTransferBufferLocation){ .transfer_buffer = renderer->transfer },
        &(SDL_GPUBufferRegion){ .buffer = renderer->orbit, .size = bytes },
        true
    );
    SDL_EndGPUCopyPass(copy);

    int exponent;
    float mantissa = (float)frexp(scale, &exponent);
    FractalUniforms uniforms = {
        .scale = mantissa,
        .scale_exponent = exponent,
        .orbit_count = message->count,
        .max_iterations = max_iterations,
    };
    SDL_PushGPUComputeUniformData(commands, 0, &uniforms, sizeof(uniforms));

    SDL_GPUStorageTextureReadWriteBinding output = {
        .texture = renderer->texture,
        .cycle = true,
    };
    SDL_GPUComputePass *compute = SDL_BeginGPUComputePass(commands, &output, 1, NULL, 0);
    if (!compute) return false;

    SDL_BindGPUComputePipeline(compute, renderer->pipeline);
    SDL_BindGPUComputeStorageBuffers(compute, 0, &renderer->orbit, 1);
    SDL_DispatchGPUCompute(compute, (width - 1) / 8 + 1, (height - 1) / 8 + 1, 1);
    SDL_EndGPUComputePass(compute);
    return true;
}

void fractal_renderer_draw(
    const FractalRenderer *renderer,
    SDL_GPUCommandBuffer *commands,
    SDL_GPUTexture *target,
    Uint32 width,
    Uint32 height
) {
    if (!target || !renderer->texture || !width || !height) return;

    SDL_BlitGPUTexture(commands, &(SDL_GPUBlitInfo){
        .source = {
            .texture = renderer->texture,
            .w = renderer->width,
            .h = renderer->height,
        },
        .destination = {
            .texture = target,
            .w = width,
            .h = height,
        },
        .load_op = SDL_GPU_LOADOP_DONT_CARE,
        .filter = SDL_GPU_FILTER_LINEAR,
    });
}
