Texture2D tex : register(t0);
SamplerState samplerLinear : register(s0);

cbuffer lightBuffer
{
    float3 sunDirection;
    float normalMapping;
    float3 sunColour;
    float3 ambient;
};

struct PS_INPUT
{
    float4 Pos : SV_POSITION;
    float3 Normal : NORMAL;
    float4 Tangent : TANGENT;
    float2 TexCoords : TEXCOORD;
};

static const float PI = 3.14159265f;

float4 PS(PS_INPUT input) : SV_Target0
{
    float4 albedo = tex.Sample(samplerLinear, input.TexCoords);
    if (albedo.a < 0.5)
    {
        discard;
    }
    float3 N = normalize(input.Normal);
    float3 L = normalize(-sunDirection);
    float3 diffuse = (albedo.rgb / PI) * sunColour * max(dot(N, L), 0.0);
    float3 ambientLight = albedo.rgb * ambient;
    return float4(diffuse + ambientLight, 1.0);
}