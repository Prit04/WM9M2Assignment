// ============================================================================
// SkyPS.hlsl - procedural sky: gradient + moving noise clouds + sun
// No textures: everything is calculated from the view direction, so the sun
// glow follows the moving sun automatically.
// ============================================================================
cbuffer skyBuffer
{
    float3 sunDirection; // same value as the lighting, so the visible sun matches the shading
    float time; // seconds, scrolls the clouds
};

struct PS_INPUT
{
    float4 Pos : SV_POSITION;
    float3 Dir : TEXCOORD0;
};

// Cheap pseudo-random number 0..1 from a 2D position (same input -> same output)
float hash(float2 p)
{
    p = frac(p * float2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return frac(p.x * p.y);
}

// Value noise: random values at whole-number grid points, smoothly blended in between
float noise(float2 p)
{
    float2 i = floor(p); // grid cell
    float2 f = frac(p); // position inside the cell, 0..1
    float2 u = f * f * (3.0 - 2.0 * f); // smoothstep curve, hides the grid lines
    float a = hash(i);
    float b = hash(i + float2(1, 0));
    float c = hash(i + float2(0, 1));
    float d = hash(i + float2(1, 1));
    return lerp(lerp(a, b, u.x), lerp(c, d, u.x), u.y); // bilinear blend of the 4 corners
}

// Fractal Brownian motion: 5 layers (octaves) of noise, each twice the frequency and
// half the strength of the last. Big shapes + finer and finer detail = cloud-like.
// (2.02 rather than 2.0 stops the layers lining up.)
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

    // --- Gradient ---
    float3 zenith = float3(0.10, 0.28, 0.65); // deep blue overhead
    float3 horizon = float3(0.62, 0.75, 0.88); // pale near the horizon
    float3 groundHaze = float3(0.35, 0.38, 0.33); // below the horizon (seen past the treeline)

    float3 sky;
    if (dir.y >= 0.0)
    {
        // pow(.., 0.5) makes the blue arrive quickly above the horizon
        sky = lerp(horizon, zenith, pow(dir.y, 0.5));
    }
    else
    {
        sky = lerp(horizon, groundHaze, saturate(-dir.y * 4.0));
    }

    // --- Clouds ---
    if (dir.y > 0.02)
    {
        // Project the direction onto a flat "cloud layer" above us: dividing by y makes clouds
        // near the horizon appear further away and squashed, like real perspective.
        // + 0.1 avoids the huge values (and stretching) as y approaches 0. Offset by time = wind.
        float2 uv = dir.xz / (dir.y + 0.1) * 1.5 + float2(time * 0.02, time * 0.01);
        float c = fbm(uv);
        c = smoothstep(0.5, 0.8, c); // only the denser parts become cloud, giving gaps of blue sky
        c *= saturate(dir.y * 5.0); // fade out near the horizon
        sky = lerp(sky, float3(0.92, 0.93, 0.95), c);
    }

    // --- Sun ---
    float3 toSun = normalize(-sunDirection);
    float s = saturate(dot(dir, toSun)); // 1 when looking straight at the sun
    sky += float3(1.0, 0.9, 0.7) * pow(s, 400.0) * 8.0; // high power: a small, very bright disc
    sky += float3(1.0, 0.8, 0.6) * pow(s, 8.0) * 0.25; // low power: a wide soft glow around it

    return float4(sky, 1.0);
}