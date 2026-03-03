// --- Uniforms (Space 1 is REQUIRED for SDL3 D3D12) ---
struct CameraData {
    float4x4 viewProj;
};
ConstantBuffer<CameraData> Camera : register(b0, space1);

// --- Input (Matches your 4-Slot SDL_GPUVertexInputState) ---
struct VS_Input {
    // Slot 0: Mesh (Per-Vertex)
    float3 pos      : TEXCOORD0; 
    // Slot 1: Place (Per-Instance)
    float3 instancePos : TEXCOORD1;
    // Slot 2: Angle (Per-Instance Quaternion)
    float4 instanceRot : TEXCOORD2;
    // Slot 3: Scale (Per-Instance)
    float3 instanceScale : TEXCOORD3;
};

struct VS_Output {
    float4 pos : SV_Position;
    float3 worldPos : TEXCOORD0;
};

// Fast Quaternion Rotation helper
float3 rotate_vector(float3 v, float4 q) {
    return v + 2.0 * cross(q.xyz, cross(q.xyz, v) + q.w * v);
}

VS_Output main(VS_Input input) {
    VS_Output output;

    // 1. Scale
    float3 localPos = input.pos * input.instanceScale;

    // 2. Rotate (Quaternion)
    float3 rotatedPos = rotate_vector(localPos, input.instanceRot);

    // 3. Translate
    float3 worldPos = rotatedPos + input.instancePos;

    // 4. Project
    output.pos = mul(Camera.viewProj, float4(worldPos, 1.0));
    output.worldPos = worldPos;

    return output;
}
