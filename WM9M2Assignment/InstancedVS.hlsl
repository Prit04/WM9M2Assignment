// ============================================================================
// InstancedVS.hlsl - vertex shader for instanced static meshes
// (grass, trees, rocks, fences, treeline...)
// One draw call renders many copies of a mesh: the mesh vertices come from slot 0
// and each instance's world matrix comes from slot 1 (PER_INSTANCE_DATA,
// see Instancing.h). Also adds wind sway for vegetation.
// ============================================================================
cbuffer instancedMeshBuffer
{
    float4x4 VP; // view * projection (shared by every instance)
    float time; // seconds, drives the sway animation
    float swayStrength; // 0 = rigid (rocks, fences); > 0 for grass and trees
    float swayHeight; // model-space height at which sway reaches full strength
};

struct VS_INPUT
{
    // Per vertex (slot 0)
    float4 Pos : POSITION;
    float3 Normal : NORMAL;
    float4 Tangent : TANGENT; // w = handedness for the bitangent
    float2 TexCoords : TEXCOORD;
    // Per instance (slot 1): the 4 rows of this copy's world matrix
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

    // Rebuild the instance's world matrix from its 4 rows.
    // Math.h stores matrices in a layout where mul(W, pos) is the correct order here
    // (the cbuffer path in the other shaders uses mul(pos, W) for the same maths).
    float4x4 W = float4x4(input.World0, input.World1, input.World2, input.World3);

    // --- Wind sway ---
    // h = 0 at the base, 1 at swayHeight and above, so roots stay planted
    float h = saturate(input.Pos.y / max(swayHeight, 0.001));

    // Phase from the instance's world position (the translation is in column 3),
    // so neighbouring plants don't all move in sync
    float phase = W[0][3] * 0.37 + W[2][3] * 0.51;

    // Two sine waves at different frequencies give a less regular motion than one
    float swayX = sin(time * 1.7 + phase) + 0.3 * sin(time * 3.1 + phase * 2.0);
    float swayZ = cos(time * 1.3 + phase * 1.3);

    // Bend in model space; h*h makes the tips move much more than the middle (a curve, not a shear)
    float4 pos = input.Pos;
    pos.x += swayX * swayStrength * h * h;
    pos.z += swayZ * swayStrength * 0.5 * h * h;
    // The normals aren't bent to match, which is fine for small sway

    // Model -> world -> clip
    float4 worldPos = mul(W, pos);
    output.Pos = mul(worldPos, VP);

    // Rotate the normal and tangent into world space with the upper 3x3 of W.
    // This is only exact for uniform scale (otherwise the inverse-transpose would be needed).
    output.Normal = normalize(mul((float3x3) W, input.Normal));
    output.Tangent.xyz = normalize(mul((float3x3) W, input.Tangent.xyz));
    output.Tangent.w = input.Tangent.w;
    output.TexCoords = input.TexCoords;

    return output;
}