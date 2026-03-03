// Logger
#include "logger/logger.hxx"

// Render Pipeline
#include "pipeline.hxx"

// SDL3 GPU API
#include <SDL3/SDL_gpu.h>

namespace Render::SDLGPU
{
    // GPU Device
    extern SDL_GPUDevice* Device;

    // Graphics Shaders
    extern SDL_GPUShader* Vertex_Shader;
    extern SDL_GPUShader* Chroma_Shader;

    // Render Target Format
    extern SDL_GPUTextureFormat Canvas_Buffer_Format;

    // Depth Stencil Format
    extern SDL_GPUTextureFormat Depth_Stencil_Format;

    // Graphics Pipeline
    extern SDL_GPUGraphicsPipeline* Graphics_Pipeline;
}

// Render Pipeline
namespace Render::SDLGPU::Pipeline
{
    // Pipeline Metadata
    SDL_GPUVertexInputState           Vertex_Input  = {};
    SDL_GPURasterizerState            Rasterizer    = {};
    SDL_GPUMultisampleState           Multisample   = {};
    SDL_GPUDepthStencilState          Depth_Stencil = {};
    SDL_GPUGraphicsPipelineTargetInfo Render_Target = {};

    // Acquire Vertex Input Data
    inline void Acquire_Vertex_Input()
    {
        // Define Buffer Descriptions
        static SDL_GPUVertexBufferDescription Buffer_Descriptions[4] = {};

        // Slot 0: The Mesh (Geometry)
        Buffer_Descriptions[0].slot               = 0;
        Buffer_Descriptions[0].pitch              = sizeof(float) * 3; // Data Vector
        Buffer_Descriptions[0].input_rate         = SDL_GPU_VERTEXINPUTRATE_VERTEX;
        Buffer_Descriptions[0].instance_step_rate = 0;

        // Slot 1: The Place (Position)
        Buffer_Descriptions[1].slot               = 1;
        Buffer_Descriptions[1].pitch              = sizeof(float) * 3; // Place Vector
        Buffer_Descriptions[1].input_rate         = SDL_GPU_VERTEXINPUTRATE_INSTANCE;
        Buffer_Descriptions[1].instance_step_rate = 1;

        // Slot 2: The Angle (Rotation)
        Buffer_Descriptions[2].slot               = 2;
        Buffer_Descriptions[2].pitch              = sizeof(float) * 4; // Angle Quaternion
        Buffer_Descriptions[2].input_rate         = SDL_GPU_VERTEXINPUTRATE_INSTANCE;
        Buffer_Descriptions[2].instance_step_rate = 1;

        // Slot 3: The Scale (Dilation)
        Buffer_Descriptions[3].slot               = 3;
        Buffer_Descriptions[3].pitch              = sizeof(float) * 3; // Scale Vector
        Buffer_Descriptions[3].input_rate         = SDL_GPU_VERTEXINPUTRATE_INSTANCE;
        Buffer_Descriptions[3].instance_step_rate = 1;

        // Define Vertex Attributes
        static SDL_GPUVertexAttribute Attributes[4] = {};

        // Attribute 0: Mesh Position (From Slot 0)
        Attributes[0].location    = 0;
        Attributes[0].buffer_slot = 0;
        Attributes[0].format      = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
        Attributes[0].offset      = 0;

        // Attribute 1: Instance Place (From Slot 1)
        Attributes[1].location    = 1;
        Attributes[1].buffer_slot = 1;
        Attributes[1].format      = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
        Attributes[1].offset      = 0;

        // Attribute 2: Instance Angle (From Slot 2)
        Attributes[2].location    = 2;
        Attributes[2].buffer_slot = 2;
        Attributes[2].format      = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4;
        Attributes[2].offset      = 0;

        // Attribute 3: Instance Scale (From Slot 3)
        Attributes[3].location    = 3;
        Attributes[3].buffer_slot = 3;
        Attributes[3].format      = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
        Attributes[3].offset      = 0;

        // Complete Vertex Input State
        Vertex_Input.vertex_buffer_descriptions = Buffer_Descriptions;
        Vertex_Input.num_vertex_buffers         = 4;
        Vertex_Input.vertex_attributes          = Attributes;
        Vertex_Input.num_vertex_attributes      = 4;
    }

    // Acquire Rasterizer Data
    inline void Acquire_Rasterizer()
    {
        // Rasterizer State
        Rasterizer.fill_mode  = SDL_GPU_FILLMODE_FILL;
        Rasterizer.cull_mode  = SDL_GPU_CULLMODE_BACK;
        Rasterizer.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;

        // Depth Bias
        Rasterizer.enable_depth_bias          = false;
        Rasterizer.depth_bias_constant_factor = 0.0f;
        Rasterizer.depth_bias_clamp           = 0.0f;
        Rasterizer.depth_bias_slope_factor    = 0.0f;

        // Depth Clipping
        Rasterizer.enable_depth_clip = true;

        // Padding: Always set to 0
        Rasterizer.padding1 = 0;
        Rasterizer.padding2 = 0;
    }

    // Acquire Multisampler
    inline void Acquire_Multisampler()
    {
        Multisample.sample_count             = SDL_GPU_SAMPLECOUNT_1; // No multisampling
        Multisample.sample_mask              = 0;                     // Must be 0
        Multisample.enable_mask              = false;                 // Must be false
        Multisample.enable_alpha_to_coverage = false;                 // Usually false
        Multisample.padding2                 = 0;
        Multisample.padding3                 = 0;
    }

    // Acquire Depth Stencil
    inline void Acquire_Depth_Stencil()
    {
        // Default Front/Back Stencil States
        SDL_GPUStencilOpState Default_Stencil = {};
        Default_Stencil.fail_op       = SDL_GPU_STENCILOP_KEEP;
        Default_Stencil.pass_op       = SDL_GPU_STENCILOP_KEEP;
        Default_Stencil.depth_fail_op = SDL_GPU_STENCILOP_KEEP;
        Default_Stencil.compare_op    = SDL_GPU_COMPAREOP_ALWAYS;

        // Depth Stencil State
        Depth_Stencil.enable_depth_test   = true;  // Look at the depth buffer
        Depth_Stencil.enable_depth_write  = true;  // Update the depth buffer with distance
        Depth_Stencil.compare_op          = SDL_GPU_COMPAREOP_LESS; // Draw if "closer" than what's there

        Depth_Stencil.back_stencil_state  = Default_Stencil;
        Depth_Stencil.front_stencil_state = Default_Stencil;
        Depth_Stencil.enable_stencil_test = false; // We don't need stencil logic yet
        
        // Masking (All bits on by default)
        Depth_Stencil.compare_mask = 0xFF;
        Depth_Stencil.write_mask   = 0xFF;

        // Zero out padding
        Depth_Stencil.padding1 = 0;
        Depth_Stencil.padding2 = 0;
        Depth_Stencil.padding3 = 0;
    }

    // Acqurie Canvas Blender
    inline void Acquire_Color_Target_Info()
    {
        // Color Target Blend State
        SDL_GPUColorTargetBlendState Blend_State = {};

        // Standard Alpha Blending (A, 1 - A)
        Blend_State.enable_blend          = false; // If you want transparency - true
        Blend_State.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
        Blend_State.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        Blend_State.color_blend_op        = SDL_GPU_BLENDOP_ADD;
        Blend_State.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        Blend_State.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
        Blend_State.alpha_blend_op        = SDL_GPU_BLENDOP_ADD;

        // Write Mask Channels
        Blend_State.enable_color_write_mask = true;
        Blend_State.color_write_mask        = 0xF; // All bits (RGBA)

        // Color Target Descriptor
        SDL_GPUColorTargetDescription Color_Target_Desc = {};
        Color_Target_Desc.format      = Canvas_Buffer_Format;
        Color_Target_Desc.blend_state = Blend_State;

        // Graphics Pipeline Target Info
        Render_Target.color_target_descriptions = &Color_Target_Desc;
        Render_Target.num_color_targets         = 1;
        Render_Target.has_depth_stencil_target  = true;
        Render_Target.depth_stencil_format      = Depth_Stencil_Format; 

        Render_Target.padding1 = 0;
        Render_Target.padding2 = 0;
        Render_Target.padding3 = 0;
    }

    // Acquire Graphics Pipeline
    bool Acquire_Graphics_Pipeline()
    {
        // Acquire Pipeline Metadata
        Acquire_Vertex_Input();
        Acquire_Rasterizer();
        Acquire_Multisampler();
        Acquire_Depth_Stencil();
        Acquire_Color_Target_Info();

        // Graphics Pipeline Create Info
        SDL_GPUGraphicsPipelineCreateInfo Pipeline_Info = {};
        Pipeline_Info.vertex_shader       = Vertex_Shader;
        Pipeline_Info.fragment_shader     = Chroma_Shader;
        Pipeline_Info.primitive_type      = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        Pipeline_Info.vertex_input_state  = Vertex_Input;
        Pipeline_Info.rasterizer_state    = Rasterizer;
        Pipeline_Info.multisample_state   = Multisample;
        Pipeline_Info.depth_stencil_state = Depth_Stencil;
        Pipeline_Info.target_info         = Render_Target;

        // Create Graphics Pipeline
        Graphics_Pipeline = SDL_CreateGPUGraphicsPipeline(Device, &Pipeline_Info);
        if (!Graphics_Pipeline)
        {
            LOG("Create GPU Graphics Pipeline Failure");
            return false;
        }

        // Success
        return true;
    }

    // Release Graphics Pipeline
    void Release_Graphics_Pipeline()
    {
        SDL_ReleaseGPUGraphicsPipeline(Device, Graphics_Pipeline);
    }
}