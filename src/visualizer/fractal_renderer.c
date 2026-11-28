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
    Uint32 orbit_count;
    Uint32 max_iterations;
    Uint32 padding;
} FractalUniforms;

_Static_assert(sizeof(FractalUniforms) == 16, "Unexpected uniform layout");

void fractal_renderer_destroy(FractalRenderer *renderer) {
    if (renderer->texture) {
        SDL_ReleaseGPUTexture(renderer->device, renderer->texture);
    }

    *renderer = (FractalRenderer){0};
}

bool fractal_renderer_init(
    FractalRenderer *renderer,
    SDL_GPUDevice *device,
    const SHM_message *message,
    Uint32 width,
    Uint32 height,
    float scale,
    Uint32 max_iterations,
    const char *shader_path
) {
    *renderer = (FractalRenderer){ .device = device };

    if (!device || !message || message->count < 2 || !width || !height ||
        !(scale > 0.0f) || !max_iterations || !shader_path ||
        message->count > UINT32_MAX / sizeof(SHM_point)) {
        return SDL_SetError("Invalid fractal renderer arguments");
    }

    SDL_GPUBuffer *orbit = NULL;
    SDL_GPUTransferBuffer *transfer = NULL;
    SDL_GPUComputePipeline *pipeline = NULL;
    SDL_GPUCommandBuffer *commands = NULL;
    bool success = false;

    Uint32 bytes = (Uint32)(message->count * sizeof(SHM_point));

    orbit = SDL_CreateGPUBuffer(device, &(SDL_GPUBufferCreateInfo){
        .usage = SDL_GPU_BUFFERUSAGE_COMPUTE_STORAGE_READ,
        .size = bytes,
    });
    if (!orbit) goto done;

    transfer = SDL_CreateGPUTransferBuffer(device, &(SDL_GPUTransferBufferCreateInfo){
        .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
        .size = bytes,
    });
    if (!transfer) goto done;

    void *mapped = SDL_MapGPUTransferBuffer(device, transfer, false);
    if (!mapped) goto done;
    memcpy(mapped, message->ref_orbit, bytes);
    SDL_UnmapGPUTransferBuffer(device, transfer);

    renderer->texture = SDL_CreateGPUTexture(device, &(SDL_GPUTextureCreateInfo){
        .type = SDL_GPU_TEXTURETYPE_2D,
        .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
        .usage = SDL_GPU_TEXTUREUSAGE_COMPUTE_STORAGE_WRITE | SDL_GPU_TEXTUREUSAGE_SAMPLER,
        .width = width,
        .height = height,
        .layer_count_or_depth = 1,
        .num_levels = 1,
        .sample_count = SDL_GPU_SAMPLECOUNT_1,
    });
    if (!renderer->texture) goto done;

    size_t code_size = 0;
    void *code = SDL_LoadFile(shader_path, &code_size);
    if (!code) goto done;

    pipeline = SDL_CreateGPUComputePipeline(device, &(SDL_GPUComputePipelineCreateInfo){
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
    if (!pipeline) goto done;

    commands = SDL_AcquireGPUCommandBuffer(device);
    if (!commands) goto done;

    SDL_GPUCopyPass *copy = SDL_BeginGPUCopyPass(commands);
    if (!copy) goto done;

    SDL_UploadToGPUBuffer(copy,
        &(SDL_GPUTransferBufferLocation){ .transfer_buffer = transfer },
        &(SDL_GPUBufferRegion){ .buffer = orbit, .size = bytes },
        false
    );
    SDL_EndGPUCopyPass(copy);

    FractalUniforms uniforms = {
        .scale = scale,
        .orbit_count = message->count,
        .max_iterations = max_iterations,
    };
    SDL_PushGPUComputeUniformData(commands, 0, &uniforms, sizeof(uniforms));

    SDL_GPUStorageTextureReadWriteBinding output = {
        .texture = renderer->texture,
    };
    SDL_GPUComputePass *compute = SDL_BeginGPUComputePass(commands, &output, 1, NULL, 0);
    if (!compute) goto done;

    SDL_BindGPUComputePipeline(compute, pipeline);
    SDL_BindGPUComputeStorageBuffers(compute, 0, &orbit, 1);
    SDL_DispatchGPUCompute(compute, (width - 1) / 8 + 1, (height - 1) / 8 + 1, 1);
    SDL_EndGPUComputePass(compute);

    success = SDL_SubmitGPUCommandBuffer(commands);
    commands = NULL;

    if (success) {
        renderer->width = width;
        renderer->height = height;
    }

done:
    if (commands) SDL_CancelGPUCommandBuffer(commands);
    if (pipeline) SDL_ReleaseGPUComputePipeline(device, pipeline);
    if (transfer) SDL_ReleaseGPUTransferBuffer(device, transfer);
    if (orbit) SDL_ReleaseGPUBuffer(device, orbit);
    if (!success) fractal_renderer_destroy(renderer);

    return success;
}

void fractal_renderer_draw(
    const FractalRenderer *renderer,
    SDL_GPUCommandBuffer *commands,
    SDL_GPUTexture *target,
    Uint32 width,
    Uint32 height
) {
    if (!target || !width || !height) return;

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
