cbuffer staticMeshBuffer
{
    float4x4 W;
    float4x4 VP;
};

struct VS_INPUT
{
    float4 Pos : POSITION;
    float3 Normal : NORMAL;
    float4 Tangent : TANGENT;
    float2 TexCoords : TEXCOORD;
};

struct PS_INPUT
{
    float4 Pos : SV_POSITION;
    float3 Dir : TEXCOORD0;
};

PS_INPUT VS(VS_INPUT input)
{
    PS_INPUT output;
    float4 worldPos = mul(input.Pos, W);
    output.Pos = mul(worldPos, VP);
    output.Pos.z = output.Pos.w * 0.99999;
    output.Dir = input.Pos.xyz;
    return output;
}