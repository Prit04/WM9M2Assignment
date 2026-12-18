cbuffer particleBuffer
{
    float4x4 VP;
    float3 cameraRight;
    float3 cameraUp;
};

struct VS_INPUT
{
    float3 Pos : PARTICLEPOS;
    float Size : PARTICLESIZE;
    float4 Colour : PARTICLECOLOUR;
    uint vertexID : SV_VertexID;
};

struct PS_INPUT
{
    float4 Pos : SV_POSITION;
    float2 UV : TEXCOORD0;
    float4 Colour : COLOR0;
};

static const float2 corners[6] =
{
    float2(-1, -1), float2(-1, 1), float2(1, 1),
    float2(-1, -1), float2(1, 1), float2(1, -1)
};

PS_INPUT VS(VS_INPUT input)
{
    PS_INPUT output;
    float2 c = corners[input.vertexID];
    float3 worldPos = input.Pos + (cameraRight * c.x + cameraUp * c.y) * (input.Size * 0.5);
    output.Pos = mul(float4(worldPos, 1.0), VP);
    output.UV = c;
    output.Colour = input.Colour;
    return output;
}