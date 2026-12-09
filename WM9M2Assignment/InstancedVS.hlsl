cbuffer instancedMeshBuffer
{
    float4x4 VP;
    float time;
    float swayStrength; 
    float swayHeight; 
};

struct VS_INPUT
{
    float4 Pos : POSITION;
    float3 Normal : NORMAL;
    float4 Tangent : TANGENT;
    float2 TexCoords : TEXCOORD;
    float4 World0 : WORLD0;
    float4 World1 : WORLD1;
    float4 World2 : WORLD2;
    float4 World3 : WORLD3;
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

    float4x4 W = float4x4(input.World0, input.World1, input.World2, input.World3);

    float h = saturate(input.Pos.y / max(swayHeight, 0.001));
    float phase = W[0][3] * 0.37 + W[2][3] * 0.51;
    float swayX = sin(time * 1.7 + phase) + 0.3 * sin(time * 3.1 + phase * 2.0);
    float swayZ = cos(time * 1.3 + phase * 1.3);
    float4 pos = input.Pos;
    
    pos.x += swayX * swayStrength * h * h; 
    pos.z += swayZ * swayStrength * 0.5 * h * h;

    float4 worldPos = mul(W, pos);
    
    output.Pos = mul(worldPos, VP);
    output.Normal = normalize(mul((float3x3) W, input.Normal));
    output.Tangent.xyz = normalize(mul((float3x3) W, input.Tangent.xyz));
    output.Tangent.w = input.Tangent.w;
    output.TexCoords = input.TexCoords;
    
    return output;
}