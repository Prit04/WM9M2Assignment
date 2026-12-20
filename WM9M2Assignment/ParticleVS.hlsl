// ============================================================================
// ParticleVS.hlsl - particle vertex shader (camera-facing billboards)
// No vertex buffer: each instance is one particle (ParticleInstance in Particles.h)
// and its quad's 6 vertices come from SV_VertexID. The corners are offset along
// the camera's right and up vectors, so the quad always faces the viewer
// whichever way they look (a spherical billboard).
// ============================================================================
cbuffer particleBuffer
{
    float4x4 VP; // view * projection
    float3 cameraRight; // camera's right vector in world space
    float3 cameraUp; // camera's up vector in world space
};

struct VS_INPUT
{
    float3 Pos : PARTICLEPOS; // per instance: world-space centre
    float Size : PARTICLESIZE; // per instance: full width of the quad
    float4 Colour : PARTICLECOLOUR; // per instance: rgb + fade
    uint vertexID : SV_VertexID; // 0..5
};

struct PS_INPUT
{
    float4 Pos : SV_POSITION;
    float2 UV : TEXCOORD0;
    float4 Colour : COLOR0;
};

// Two triangles covering -1..1, also used as the UV so the pixel shader can measure distance from the centre
static const float2 corners[6] =
{
    float2(-1, -1), float2(-1, 1), float2(1, 1),
    float2(-1, -1), float2(1, 1), float2(1, -1)
};

PS_INPUT VS(VS_INPUT input)
{
    PS_INPUT output;
    float2 c = corners[input.vertexID];

    // Expand the centre point into a quad in the camera's plane (x0.5 because the corners go from -1 to 1)
    float3 worldPos = input.Pos + (cameraRight * c.x + cameraUp * c.y) * (input.Size * 0.5);

    // Already in world space, so only VP is needed (no world matrix)
    output.Pos = mul(float4(worldPos, 1.0), VP);
    output.UV = c;
    output.Colour = input.Colour;
    return output;
}