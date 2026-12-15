struct PS_INPUT
{
    float4 Pos : SV_POSITION;
    float3 Dir : TEXCOORD0;
};

float4 PS(PS_INPUT input) : SV_Target0
{
    float3 dir = normalize(input.Dir);

    float3 zenith = float3(0.10, 0.28, 0.65);
    float3 horizon = float3(0.62, 0.75, 0.88);
    float3 groundHaze = float3(0.35, 0.38, 0.33);

    float3 sky;
    if (dir.y >= 0.0)
    {
        sky = lerp(horizon, zenith, pow(dir.y, 0.5));
    }
    else
    {
        sky = lerp(horizon, groundHaze, saturate(-dir.y * 4.0));
    }
    return float4(sky, 1.0);
}