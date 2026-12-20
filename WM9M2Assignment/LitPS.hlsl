// ============================================================================
// LitPS.hlsl - main lit pixel shader (static meshes and instanced scenery)
//   - alpha test for cut-out leaves and grass
//   - two-sided lighting (back faces flip their normal)
//   - tangent-space normal mapping (TBN matrix)
//   - Lambert diffuse from the sun + a constant ambient term
// Textures: t0 = albedo, t1 = normal map, next to each other in the material's
// descriptor table (see MaterialTable.h).
// ============================================================================
Texture2D tex : register(t0); // albedo (base colour), alpha = cut-out mask
Texture2D normalsTex : register(t1); // tangent-space normal map (_nh texture, UNORM)
SamplerState samplerLinear : register(s0);

// Filled by Lighting::apply(). Variables are found by name through shader reflection,
// so the packing here (normalMapping sharing the first 16-byte register) is handled automatically.
cbuffer lightBuffer
{
    float3 sunDirection; // direction the light travels
    float normalMapping; // 1 = on, 0 = off
    float3 sunColour;
    float3 ambient;
};

struct PS_INPUT
{
    float4 Pos : SV_POSITION;
    float3 Normal : NORMAL; // world space
    float4 Tangent : TANGENT; // world space; w = bitangent sign (+1/-1)
    float2 TexCoords : TEXCOORD;
};

static const float PI = 3.14159265f;

float4 PS(PS_INPUT input, bool isFrontFace : SV_IsFrontFace) : SV_Target0
{
    float4 albedo = tex.Sample(samplerLinear, input.TexCoords);

    // Alpha test: throw away transparent texels so leaf and grass cards have proper shapes.
    // Cheaper than alpha blending, and needs no sorting, but gives hard edges.
    if (albedo.a < 0.5)
    {
        discard;
    }
    float3 mapNormal = normalsTex.Sample(samplerLinear, input.TexCoords).xyz;

    // Interpolation shortens normals, so re-normalise
    float3 N = normalize(input.Normal);

    // Leaves and grass are single quads drawn with culling off; when we see the
    // back side, flip the normal so it faces the camera and is lit correctly
    if (!isFrontFace)
    {
        N = -N;
    }

    // --- Normal mapping ---
    // Skip it if turned off (N key) or if the mesh has no tangents
    float3 T = input.Tangent.xyz;
    if (normalMapping > 0.5 && dot(T, T) > 0.0001)
    {
        // Gram-Schmidt: make T exactly perpendicular to N again after interpolation
        T = normalize(T - dot(T, N) * N);
        // Bitangent; w fixes the direction for mirrored UVs
        float3 B = cross(N, T) * input.Tangent.w;
        // Rows T, B, N: converts a tangent-space vector into world space
        float3x3 TBN = float3x3(T, B, N);
        // The texture stores -1..1 as 0..1, so unpack it
        mapNormal = mapNormal * 2.0 - 1.0;
        N = normalize(mul(mapNormal, TBN));
    }

    // --- Lighting ---
    float3 L = normalize(-sunDirection); // towards the sun

    // Lambert: diffuse BRDF = albedo / PI, times the incoming light, times cos(angle) (clamped so faces away get 0)
    float3 diffuse = (albedo.rgb / PI) * sunColour * max(dot(N, L), 0.0);

    // Constant ambient so the unlit sides aren't pure black (no shadows or GI)
    float3 ambientLight = albedo.rgb * ambient;

    return float4(diffuse + ambientLight, 1.0);
}