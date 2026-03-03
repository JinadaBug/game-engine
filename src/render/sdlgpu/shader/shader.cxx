// Logger
#include "logger/logger.hxx"

// Config
#include "config/config.hxx"

// Render Shader
#include "shader.hxx"

// SDL3 GPU API
#include <SDL3/SDL_gpu.h>

// SDL3 Filesystem
#include <SDL3/SDL_filesystem.h>

// String
#include <string>

// External Render Data
namespace Render::SDLGPU
{
    // GPU Device
    extern SDL_GPUDevice* Device;

    // Shader Format
    extern const char*         Shader_Tail;
    extern SDL_GPUShaderFormat Shader_Format;

    // Graphics Shaders
    extern SDL_GPUShader* Vertex_Shader;
    extern SDL_GPUShader* Chroma_Shader;
}

// Render Shader Module
namespace Render::SDLGPU::Shader
{
    // Acquire Shader Format
    bool Acquire_Shader_Format()
    {
        SDL_GPUShaderFormat Supported_Formats = SDL_GetGPUShaderFormats(Device);

        if (Supported_Formats & SDL_GPU_SHADERFORMAT_SPIRV)
        {
            Shader_Format = SDL_GPU_SHADERFORMAT_SPIRV;
            Shader_Tail = ".spv";
            return true;
        }
        
        else if (Supported_Formats & SDL_GPU_SHADERFORMAT_DXIL)
        {
            Shader_Format = SDL_GPU_SHADERFORMAT_DXIL;
            Shader_Tail = ".dxil";
            return true;
        }
        
        else if (Supported_Formats & SDL_GPU_SHADERFORMAT_MSL)
        {
            Shader_Format = SDL_GPU_SHADERFORMAT_MSL;
            Shader_Tail = ".msl";
            return true;
        }

        else return false;
    }

    // Load Shader File
    inline Uint8* Load_Shader_File(const char* Name, const char* Tail, size_t& Size)
    {
        const char* Base_Path = SDL_GetBasePath(); 
        if (!Base_Path)
        {
            LOG("Base Path Acquisition Failure");
            return nullptr;
        }

        std::string Full_Path = std::string(Base_Path) + "../" + std::string(Config::Path::Shaders) + "/" + Name + Tail;

        // Open Binary File
        SDL_IOStream* Stream = SDL_IOFromFile(Full_Path.c_str(), "rb");
        if (!Stream)
        {
            LOG("Shader File Opening Failure");
            Size = 0;
            return nullptr;
        }

        // Get Size
        Size = (size_t)SDL_GetIOSize(Stream);

        // Allocate Shader Code Buffer
        Uint8* Buffer = (Uint8*)SDL_malloc(Size);
        if (Buffer)
        {
            if (SDL_ReadIO(Stream, Buffer, Size) != Size)
            {
                LOG("Shader Content Evluation Failure");
                SDL_free(Buffer);
                Buffer = nullptr;
                Size = 0;
            }
        }

        SDL_CloseIO(Stream);
        return Buffer;
    }

    // Acquire Vertex Shader
    bool Acquire_Vertex_Shader()
    {
        // Load Shader File
        size_t Shader_Size = 0;
        Uint8* Shader_Code = Load_Shader_File("vertex", Shader_Tail, Shader_Size); 

        // Create Vertex Shader Info
        SDL_GPUShaderCreateInfo Vertex_Shader_Info = {};
        Vertex_Shader_Info.code       = Shader_Code;
        Vertex_Shader_Info.code_size  = Shader_Size;
        Vertex_Shader_Info.entrypoint = "main";

        // Vertex Shader Format
        Vertex_Shader_Info.format = Shader_Format;
        Vertex_Shader_Info.stage  = SDL_GPU_SHADERSTAGE_VERTEX;

        // Vertex Shader Resources
        Vertex_Shader_Info.num_samplers         = 0;
        Vertex_Shader_Info.num_storage_textures = 0;
        Vertex_Shader_Info.num_storage_buffers  = 0;
        Vertex_Shader_Info.num_uniform_buffers  = 1;

        // Create Vertex Shader
        Vertex_Shader = SDL_CreateGPUShader(Device, &Vertex_Shader_Info);
        SDL_free(Shader_Code);

        // Validate Shader
        if (!Vertex_Shader)
        {
            LOG("Vertex Shader Loading Failure");
            return false;
        }

        // Success
        return true;
    }

    // Acquire Chroma Shader
    bool Acquire_Chroma_Shader()
    {
        // Load Shader File
        size_t Shader_Size = 0;
        Uint8* Shader_Code = Load_Shader_File("chroma", Shader_Tail, Shader_Size); 

        // Create Chroma Shader Info
        SDL_GPUShaderCreateInfo Chroma_Shader_Info = {};
        Chroma_Shader_Info.code       = Shader_Code;
        Chroma_Shader_Info.code_size  = Shader_Size;
        Chroma_Shader_Info.entrypoint = "main";

        // Chroma Shader Format
        Chroma_Shader_Info.format = Shader_Format;
        Chroma_Shader_Info.stage  = SDL_GPU_SHADERSTAGE_FRAGMENT;

        // Chroma Shader Resources
        Chroma_Shader_Info.num_samplers         = 1;
        Chroma_Shader_Info.num_storage_textures = 0;
        Chroma_Shader_Info.num_storage_buffers  = 0;
        Chroma_Shader_Info.num_uniform_buffers  = 0;

        // Create Chroma Shader
        Chroma_Shader = SDL_CreateGPUShader(Device, &Chroma_Shader_Info);
        SDL_free(Shader_Code);

        // Validate Shader
        if (!Chroma_Shader)
        {
            LOG("Chroma Shader Loading Failure");
            return false;
        }

        // Success
        return true;
    }

    // Release Vertex Shader
    void Release_Vertex_Shader()
    {
        SDL_ReleaseGPUShader(Device, Vertex_Shader);
    }

    // Release Chroma Shader
    void Release_Chroma_Shader()
    {
        SDL_ReleaseGPUShader(Device, Chroma_Shader);
    }
}