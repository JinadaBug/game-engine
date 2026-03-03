#pragma once

// Render Texture
namespace Render::SDLGPU::Texture
{
    // Acquire Canvas Buffer
    bool Acquire_Canvas_Buffer();

    // Acquire Depth Stencil
    bool Acquire_Depth_Stencil();

    // Release Canvas Buffer
    void Release_Canvas_Buffer();

    // Release Depth Stencil
    void Release_Depth_Stencil();

    // Acquire Canvas Buffer Format
    bool Acquire_Canvas_Buffer_Format();

    // Acquire Depth Stencil Format
    bool Acquire_Depth_Stencil_Format();
}