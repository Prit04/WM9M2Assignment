// ============================================================================
// SkyVS.hlsl - sky dome vertex shader
// The dome is a unit sphere scaled up and centred on the camera every frame
// so you can never walk up to its edge.
// ============================================================================
cbuffer staticMeshBuffer
{
    float4x4 W; // translation to the camera * scale
    float4x4 VP;
};

struct VS_INPUT
{
    float4 Pos : POSITION;
    float3 Normal : NORMAL; // unused, part of the shared static vertex format
    float4 Tangent : TANGENT; // unused
    float2 TexCoords : TEXCOORD; // unused
};

struct PS_INPUT
{
    float4 Pos : SV_POSITION;
    float3 Dir : TEXCOORD0; // view direction for this point of the sky
};

PS_INPUT VS(VS_INPUT input)
{
    PS_INPUT output;
    float4 worldPos = mul(input.Pos, W);
    output.Pos = mul(worldPos, VP);

    // Force depth to (almost) 1.0 after the perspective divide (z/w), i.e. the far plane.
    // The sky is then behind everything, whatever the dome's real size, and because it's
    // drawn after the world, the depth test skips every pixel already covered by scenery.
    output.Pos.z = output.Pos.w * 0.99999;

    // The model-space position on a unit sphere centred on the camera IS the direction we're looking
    output.Dir = input.Pos.xyz;
    return output;
}