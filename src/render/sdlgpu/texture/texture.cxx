// Logger
#include "logger/logger.hxx"

// Render Texture
#include "texture.hxx"

// SDL3 GPU API
#include <SDL3/SDL_gpu.h>

// Atomic
#include <atomic>

// External Window Data
namespace Window
{
    extern Uint32      Width;
    extern Uint32      Height;
}

// External Render Data
namespace Render::SDLGPU
{
    // GPU Device
    extern SDL_GPUDevice* Device;

    // Render Target Format
    extern SDL_GPUTextureFormat Canvas_Buffer_Format;

    // Depth Stencil Format
    extern SDL_GPUTextureFormat Depth_Stencil_Format;

    // Render Target Textures
    namespace Canvas
    {
        extern std::atomic<SDL_GPUTexture*> Fetch;
        extern std::atomic<SDL_GPUTexture*> Trade;
        extern std::atomic<SDL_GPUTexture*> Write;
    }

    // Depth Stencil Texture
    extern SDL_GPUTexture* Depth_Stencil;
}

// Render Texture Module
namespace Render::SDLGPU::Texture
{
    // Acquire Canvas Buffer
    bool Acquire_Canvas_Buffer()
    {
        // Create Canvas Info
        SDL_GPUTextureCreateInfo Canvas_Info = {};
        Canvas_Info.type                 = SDL_GPU_TEXTURETYPE_2D;
        Canvas_Info.format               = Canvas_Buffer_Format;
        Canvas_Info.usage                = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
        Canvas_Info.width                = Window::Width;
        Canvas_Info.height               = Window::Height;
        Canvas_Info.layer_count_or_depth = 1;
        Canvas_Info.num_levels           = 1;
        Canvas_Info.sample_count         = SDL_GPU_SAMPLECOUNT_1;

        // Create Canvas Textures
        Canvas::Fetch.store(SDL_CreateGPUTexture(Device, &Canvas_Info), std::memory_order_release);
        Canvas::Trade.store(SDL_CreateGPUTexture(Device, &Canvas_Info), std::memory_order_release);
        Canvas::Write.store(SDL_CreateGPUTexture(Device, &Canvas_Info), std::memory_order_release);

        // Validate Canvas Textures
        if (!Canvas::Fetch.load(std::memory_order_acquire) ||
            !Canvas::Trade.load(std::memory_order_acquire) ||
            !Canvas::Write.load(std::memory_order_acquire)
        )
        {
            LOG("Render Target View Creation Failed");
            return false;
        }

        // Success
        return true;
    }

    // Acquire Depth Stencil
    bool Acquire_Depth_Stencil()
    {
        // Create Depth Stencil Info
        SDL_GPUTextureCreateInfo Depth_Stencil_Info = {};
        Depth_Stencil_Info.type                 = SDL_GPU_TEXTURETYPE_2D;
        Depth_Stencil_Info.format               = Depth_Stencil_Format;
        Depth_Stencil_Info.usage                = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
        Depth_Stencil_Info.width                = Window::Width;
        Depth_Stencil_Info.height               = Window::Height;
        Depth_Stencil_Info.layer_count_or_depth = 1;
        Depth_Stencil_Info.num_levels           = 1;
        Depth_Stencil_Info.sample_count         = SDL_GPU_SAMPLECOUNT_1;

        // Create Depth Stencil
        Depth_Stencil = SDL_CreateGPUTexture(Device, &Depth_Stencil_Info);

        // Validate Depth Stencil
        if (!Depth_Stencil)
        {
            LOG("Depth Stencil View Creation Failed");
            return false;
        }

        // Success
        return true;
    }

    // Release Canvas Buffer
    void Release_Canvas_Buffer()
    {
        SDL_ReleaseGPUTexture(Device, Canvas::Fetch.load(std::memory_order_acquire));
        SDL_ReleaseGPUTexture(Device, Canvas::Trade.load(std::memory_order_acquire));
        SDL_ReleaseGPUTexture(Device, Canvas::Write.load(std::memory_order_acquire));
    }

    // Release Depth Stencil
    void Release_Depth_Stencil()
    {
        SDL_ReleaseGPUTexture(Device, Depth_Stencil);
    }

    // Acquire Canvas Buffer Format
    bool Acquire_Canvas_Buffer_Format()
    {
        bool Result = SDL_GPUTextureSupportsFormat(
            Device,
            SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
            SDL_GPU_TEXTURETYPE_2D,
            SDL_GPU_TEXTUREUSAGE_COLOR_TARGET
        );

        if (!Result) return false;
        Canvas_Buffer_Format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;

        Result = SDL_GPUTextureSupportsFormat(
            Device,
            SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT,
            SDL_GPU_TEXTURETYPE_2D,
            SDL_GPU_TEXTUREUSAGE_COLOR_TARGET
        );

        if (!Result) return true;
        Canvas_Buffer_Format = SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT;
    
        // Success
        return true;
    }

    // Acquire Depth Stencil Format
    bool Acquire_Depth_Stencil_Format()
    {
        bool Result = false;

        if (SDL_GPUTextureSupportsFormat(
            Device,
            SDL_GPU_TEXTUREFORMAT_D24_UNORM_S8_UINT,
            SDL_GPU_TEXTURETYPE_2D,
            SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET
        ))
        {
            Depth_Stencil_Format = SDL_GPU_TEXTUREFORMAT_D24_UNORM_S8_UINT;
            Result = true;
        }

        if (SDL_GPUTextureSupportsFormat(
            Device,
            SDL_GPU_TEXTUREFORMAT_D32_FLOAT_S8_UINT,
            SDL_GPU_TEXTURETYPE_2D,
            SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET
        ))
        {
            Depth_Stencil_Format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT_S8_UINT;
            Result = true;
        }
    
        // Success
        return Result;
    }
}