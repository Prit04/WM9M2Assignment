cbuffer skyBuffer
{
    float3 sunDirection;
    float time;
};

struct PS_INPUT
{
    float4 Pos : SV_POSITION;
    float3 Dir : TEXCOORD0;
};

float hash(float2 p)
{
    p = frac(p * float2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return frac(p.x * p.y);
}

float noise(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    float2 u = f * f * (3.0 - 2.0 * f);
    float a = hash(i);
    float b = hash(i + float2(1, 0));
    float c = hash(i + float2(0, 1));
    float d = hash(i + float2(1, 1));
    return lerp(lerp(a, b, u.x), lerp(c, d, u.x), u.y);
}

//fractral noise 
float fbm(float2 p)
{
    float v = 0.0;
    float amplitude = 0.5;
    for (int i = 0; i < 5; i++)
    {
        v += amplitude * noise(p);
        p *= 2.02;
        amplitude *= 0.5;
    }
    return v;
}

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
    
    if (dir.y > 0.02)
    {
        float2 uv = dir.xz / (dir.y + 0.1) * 1.5 + float2(time * 0.02, time * 0.01);
        float c = fbm(uv);
        c = smoothstep(0.5, 0.8, c); // only the denser parts become cloud
        c *= saturate(dir.y * 5.0); // fade out near the horizon
        sky = lerp(sky, float3(0.92, 0.93, 0.95), c);
    }
    
    float3 toSun = normalize(-sunDirection);
    float s = saturate(dot(dir, toSun));
    sky += float3(1.0, 0.9, 0.7) * pow(s, 400.0) * 8.0;
    sky += float3(1.0, 0.8, 0.6) * pow(s, 8.0) * 0.25;
    
    return float4(sky, 1.0);
}