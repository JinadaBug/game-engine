#pragma once

// Render Shader
namespace Render::SDLGPU::Shader
{
    // Acquire Shader Format
    bool Acquire_Shader_Format();

    // Acquire Vertex Shader
    bool Acquire_Vertex_Shader();

    // Acquire Chroma Shader
    bool Acquire_Chroma_Shader();

    // Release Vertex Shader
    void Release_Vertex_Shader();

    // Release Chroma Shader
    void Release_Chroma_Shader();
}