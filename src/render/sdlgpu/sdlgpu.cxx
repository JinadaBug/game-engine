// Logger
#include "logger/logger.hxx"

// Atomic
#include <atomic>

// SDL GPU Module
#include <SDL3/SDL_gpu.h>

// SDL GPU
#include "sdlgpu.hxx"

// Render Textures
#include "texture/texture.hxx"

// Render Shaders
#include "shader/shader.hxx"

// Render Pipeline
#include "pipeline/pipeline.hxx"

// Window Variables
namespace Window
{
    extern Uint32      Width;
    extern Uint32      Height;
    extern SDL_Window* Instance;
}

// SDL GPU API
namespace Render::SDLGPU
{
    // Module Status
    bool STATUS = false;

    // SDL GPU Configuration
    SDL_GPUDevice*              Device           = nullptr;
    SDL_GPUPresentMode          Present_Mode     = SDL_GPU_PRESENTMODE_MAILBOX;
    SDL_GPUSwapchainComposition Swap_Composition = SDL_GPU_SWAPCHAINCOMPOSITION_SDR_LINEAR;

    // Graphics Pipeline
    SDL_GPUGraphicsPipeline* Graphics_Pipeline = nullptr;

    // Ready Flag
    std::atomic_bool Ready = false;

    // Render Target Format
    SDL_GPUTextureFormat Canvas_Buffer_Format = SDL_GPU_TEXTUREFORMAT_INVALID;

    // Depth Stencil Format
    SDL_GPUTextureFormat Depth_Stencil_Format = SDL_GPU_TEXTUREFORMAT_INVALID;

    // Render Target Textures
    namespace Canvas
    {
        std::atomic<SDL_GPUTexture*> Fetch = nullptr;
        std::atomic<SDL_GPUTexture*> Trade = nullptr;
        std::atomic<SDL_GPUTexture*> Write = nullptr;
    }

    // Depth Stencil Texture
    SDL_GPUTexture* Depth_Stencil = nullptr;

    // Shader Format
    const char*         Shader_Tail   = "";
    SDL_GPUShaderFormat Shader_Format = SDL_GPU_SHADERFORMAT_INVALID;

    // Graphics Shaders
    SDL_GPUShader* Vertex_Shader = nullptr;
    SDL_GPUShader* Chroma_Shader = nullptr;

    // Shader Format Flags
    inline constexpr SDL_GPUShaderFormat Flags = SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_MSL;

    // Init SDLGPU
    bool Init()
    {
        // Check Module Status
        if (STATUS) return true;

        // Create Device
        Device = SDL_CreateGPUDevice(Flags, false, nullptr);
        if (!Device)
        {
            LOG("Create GPU Device Failure");
            return false;
        }

        // Set One Frame In Flight
        if (!SDL_SetGPUAllowedFramesInFlight(Device, 1))
        {
            LOG("Set GPU Frames In Flight Failure");
            return false;
        }

        // Claim Window For GPU Device
        if (!SDL_ClaimWindowForGPUDevice(Device, Window::Instance))
        {
            LOG("Claim Window For GPU Device Failure");
            return false;
        }

        // Check For Present Mode Support
        if (!SDL_WindowSupportsGPUPresentMode(Device, Window::Instance, Present_Mode))
        {
            Present_Mode = SDL_GPU_PRESENTMODE_VSYNC;
        }

        // Check Swapchain Composition Support
        if (!SDL_WindowSupportsGPUSwapchainComposition(Device, Window::Instance, Swap_Composition))
        {
            Swap_Composition = SDL_GPU_SWAPCHAINCOMPOSITION_SDR;
        }

        // Apply Parameters To Swapchain
        if (!SDL_SetGPUSwapchainParameters(Device, Window::Instance, Swap_Composition, Present_Mode))
        {
            LOG("Set GPU Swapchain Parameters Failure");
            return false;
        }

        // Query Canvas Buffer Format
        if (!Texture::Acquire_Canvas_Buffer_Format())
        {
            LOG("Canvas Buffer Format Acquisition Failure");
            return false;
        }

        // Query Depth Stencil Format
        if (!Texture::Acquire_Depth_Stencil_Format())
        {
            LOG("Depth Stencil Format Acquisition Failure");
            return false;
        }

        // Create Canvas Buffer
        if (!Texture::Acquire_Canvas_Buffer())
        {
            LOG("Canvas Buffer Acquisition Failure");
            return false;
        }

        // Create Depth Stencil
        if (!Texture::Acquire_Depth_Stencil())
        {
            LOG("Depth Stencil Acquisition Failure");
            return false;
        }

        // Acquire Shader Format
        if (!Shader::Acquire_Shader_Format())
        {
            LOG("Shader Format Acquisition Failure");
            return false;
        }

        // Acquire Vertex Shader
        if (!Shader::Acquire_Vertex_Shader())
        {
            LOG("Vertex Shader Acquisition Failure");
            return false;
        }

        // Acquire Chroma Shader
        if (!Shader::Acquire_Chroma_Shader())
        {
            LOG("Chroma Shader Acquisition Failure");
            return false;
        }

        // Acquire Graphics Pipeline
        if (!Pipeline::Acquire_Graphics_Pipeline())
        {
            LOG("Graphics Pipeline Acquisition Failure");
            return false;
        }

        // Success
        STATUS = true;
        return true;
    }

    // Quit SDLGPU
    void Quit()
    {
        // Check Module Status
        if (!STATUS) return;

        // Clear Data
        Ready.store(false, std::memory_order_release);

        // Release Graphic Pipeline
        Pipeline::Release_Graphics_Pipeline();

        // Release Shaders
        Shader::Release_Chroma_Shader();
        Shader::Release_Vertex_Shader();

        // Release Local Textures
        Texture::Release_Depth_Stencil();
        Texture::Release_Canvas_Buffer();

        // Release Window From GPU Device
        SDL_ReleaseWindowFromGPUDevice(Device, Window::Instance);

        // Destroy Device
        SDL_DestroyGPUDevice(Device);

        // Closure
        STATUS = false;
    }

    // Copy Call
    bool Copy()
    {
        // Check Module Status
        if (!STATUS) return false;

        // If Texture Is Not Ready - Skip
        if (!Ready.load(std::memory_order_acquire)) return true;

        // Acquire Copy Command Buffer
        SDL_GPUCommandBuffer* Copy_Buffer = SDL_AcquireGPUCommandBuffer(Device);
        if (!Copy_Buffer)
        {
            LOG("Acquire Copy Command Buffer Failure");
            return false;
        }

        // Acquire Swapchain
        Uint32          Swap_Width   = 0;
        Uint32          Swap_Height  = 0;
        SDL_GPUTexture* Swap_Texture = nullptr;
        if (!SDL_AcquireGPUSwapchainTexture(Copy_Buffer, Window::Instance, &Swap_Texture, &Swap_Width, &Swap_Height))
        {
            LOG("Acquire Swapchain Texture Failure");
            return false;
        }

        // Swap Render Target View Buffer Textures
        Canvas::Fetch = Canvas::Trade.exchange(Canvas::Fetch, std::memory_order_acq_rel);

        // Copy Swapchain
        if (Swap_Texture)
        {
            SDL_GPUBlitRegion Internal = {};
            Internal.texture           = Canvas::Fetch.load(std::memory_order_acquire);
            Internal.w                 = Window::Width;
            Internal.h                 = Window::Height;

            SDL_GPUBlitRegion External = {};
            External.texture           = Swap_Texture;
            External.w                 = Swap_Width;
            External.h                 = Swap_Height;

            SDL_GPUBlitInfo Copy_Info = {};
            Copy_Info.source          = Internal;
            Copy_Info.destination     = External;
            Copy_Info.filter          = SDL_GPU_FILTER_LINEAR;

            // Copy Swapchain Texture
            SDL_BlitGPUTexture(Copy_Buffer, &Copy_Info);
        }

        // Submit Draw Command Buffer
        if (!SDL_SubmitGPUCommandBuffer(Copy_Buffer))
        {
            LOG("Submit Copy Command Buffer Failure");
            return false;
        }

        // Success
        return true;
    }

    // Render Pass
    inline void Render_Pass(SDL_GPUCommandBuffer* Draw_Buffer)
    {
        // Render Target Attachment
        SDL_GPUColorTargetInfo Color_Target_Info = {};
        Color_Target_Info.texture     = Canvas::Write.load(std::memory_order_acquire);
        Color_Target_Info.clear_color = { 0.0f, 0.0f, 0.0f, 1.0f };
        Color_Target_Info.load_op     = SDL_GPU_LOADOP_CLEAR;
        Color_Target_Info.store_op    = SDL_GPU_STOREOP_STORE;

        // Depth Stencil Attachment
        SDL_GPUDepthStencilTargetInfo Depth_Target_Info = {};
        Depth_Target_Info.texture          = Depth_Stencil;
        Depth_Target_Info.clear_depth      = 1.0f;
        Depth_Target_Info.clear_stencil    = 0;
        Depth_Target_Info.load_op          = SDL_GPU_LOADOP_CLEAR;
        Depth_Target_Info.store_op         = SDL_GPU_STOREOP_DONT_CARE;
        Depth_Target_Info.stencil_load_op  = SDL_GPU_LOADOP_DONT_CARE;
        Depth_Target_Info.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
        Depth_Target_Info.cycle            = true;

        // Begin Render Pass
        SDL_GPURenderPass* Pass = SDL_BeginGPURenderPass(Draw_Buffer, &Color_Target_Info, 1, &Depth_Target_Info);

        // Bind Graphics Pipeline
        SDL_BindGPUGraphicsPipeline(Pass, Graphics_Pipeline);

        // Draw GPU Primitives
        SDL_DrawGPUPrimitives(Pass, 3, 1, 0, 0); // UNCLEAR - Gotta figure this line out

        // End Render Pass
        SDL_EndGPURenderPass(Pass);
    }

    // Draw Call
    bool Draw()
    {
        // Check Module Status
        if (!STATUS) return false;

        // Set Busy Flag - Textures Are Not Ready
        Ready.store(false, std::memory_order_release);

        // Compute Pass Here

        // Acquire Draw Command Buffer
        SDL_GPUCommandBuffer* Draw_Buffer = SDL_AcquireGPUCommandBuffer(Device);
        if (!Draw_Buffer)
        {
            LOG("Acquire Draw Command Buffer Failure");
            return false;
        }

        // Render Pass
        Render_Pass(Draw_Buffer);

        // Submit Draw Command Buffer
        if (!SDL_SubmitGPUCommandBuffer(Draw_Buffer))
        {
            LOG("Submit Draw Command Buffer Failure");
            return false;
        }

        // Swap Render Target View Buffer Textures
        Canvas::Write = Canvas::Trade.exchange(Canvas::Write, std::memory_order_acq_rel);

        // Set Busy Flag - Textures Are Ready
        Ready.store(true, std::memory_order_release);

        // Success
        return true;
    }
}