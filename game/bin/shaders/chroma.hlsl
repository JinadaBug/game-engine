// --- Samplers (Space 2 is REQUIRED for SDL3 D3D12) ---
Texture2D Texture : register(t0, space2);
SamplerState Sampler : register(s0, space2);

struct PS_Input {
    float4 pos : SV_Position;
    float3 worldPos : TEXCOORD0;
};

float4 main(PS_Input input) : SV_Target {
    // Basic test: Output world position as color 
    // (Or sample the texture if you have one bound)
    return float4(abs(sin(input.worldPos)), 1.0);
}