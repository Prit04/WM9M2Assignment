Texture2D tex : register(t0);
Texture2D normalsTex : register(t1);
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

float4 PS(PS_INPUT input, bool isFrontFace : SV_IsFrontFace) : SV_Target0
{
    float4 albedo = tex.Sample(samplerLinear, input.TexCoords);
    if (albedo.a < 0.5)
    {
        discard;
    }
    float3 mapNormal = normalsTex.Sample(samplerLinear, input.TexCoords).xyz;
    
    float3 N = normalize(input.Normal);
    if (!isFrontFace)
    {
        N = -N;
    }
    
    float3 T = input.Tangent.xyz;
    if (normalMapping > 0.5 && dot(T, T) > 0.0001)
    {
        T = normalize(T - dot(T, N) * N);
        float3 B = cross(N, T) * input.Tangent.w;
        float3x3 TBN = float3x3(T, B, N);
        mapNormal = mapNormal * 2.0 - 1.0;
        N = normalize(mul(mapNormal, TBN));
    }
    
    float3 L = normalize(-sunDirection);
    float3 diffuse = (albedo.rgb / PI) * sunColour * max(dot(N, L), 0.0);
    float3 ambientLight = albedo.rgb * ambient;
    return float4(diffuse + ambientLight, 1.0);
}