:: Vertex Shader
dxc.exe -T vs_6_0 -E main -Fo vertex.dxil vertex.hlsl

:: Fragment Shader
dxc.exe -T ps_6_0 -E main -Fo chroma.dxil chroma.hlsl