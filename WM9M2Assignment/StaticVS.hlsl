// ============================================================================
// StaticVS.hlsl - vertex shader for single static objects (one draw per object)
// Used for the ground, the containers and the debug boxes.
// Paired with LitPS (TEXTURED_SHADER) or NormalPS (STATIC_SHADER, debug).
// ============================================================================
cbuffer staticMeshBuffer
{
    float4x4 W; // this object's world matrix
    float4x4 VP; // view * projection
};

struct VS_INPUT
{
    float4 Pos : POSITION;
    float3 Normal : NORMAL;
    float4 Tangent : TANGENT; // w = bitangent sign
    float2 TexCoords : TEXCOORD;
};

struct PS_INPUT
{
    float4 Pos : SV_POSITION;
    float3 Normal : NORMAL;
    float4 Tangent : TANGENT;
    float2 TexCoords : TEXCOORD;
};

PS_INPUT VS(VS_INPUT input)
{
    PS_INPUT output;

    // Model -> world -> clip (row-vector order: pos * W * VP)
    output.Pos = mul(input.Pos, W);
    output.Pos = mul(output.Pos, VP);

    // Rotate the normal and tangent into world space using the upper 3x3 of W (no translation).
    // Not normalised here: LitPS normalises after interpolation anyway.
    // Exact only for uniform scale, which is all the level uses.
    output.Normal = mul(input.Normal, (float3x3) W);
    output.Tangent.xyz = mul(input.Tangent.xyz, (float3x3) W);
    output.Tangent.w = input.Tangent.w;

    output.TexCoords = input.TexCoords;
    return output;
}