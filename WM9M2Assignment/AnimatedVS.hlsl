// ============================================================================
// AnimatedVS.hlsl - skinned mesh vertex shader
// Linear blend skinning: each vertex is attached to up to 4 bones with weights.
// The bone matrices are blended by weight, then applied to the vertex,
// before the usual world and view-projection transforms.
// Used by the T-Rex, the farm animals and the first-person gun.
// ============================================================================

cbuffer animatedMeshBuffer
{
    float4x4 W; // world matrix (position, rotation, scale of the character)
    float4x4 VP; // view * projection
    float4x4 bones[256]; // final bone matrices for this frame
};

struct VS_INPUT
{
    float4 Pos : POSITION;
    float3 Normal : NORMAL;
    float4 Tangent : TANGENT; // xyz = tangent, w = handedness sign (for normal mapping)
    float2 TexCoords : TEXCOORD;
    uint4 BoneIDs : BONEIDS; // the 4 bones this vertex follows
    float4 BoneWeights : BONEWEIGHTS; // how much each of those bones affects it (they sum to 1)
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

    // Blend the 4 bone matrices by their weights into one skinning matrix
    float4x4 transform = bones[input.BoneIDs[0]] * input.BoneWeights[0];
    transform += bones[input.BoneIDs[1]] * input.BoneWeights[1];
    transform += bones[input.BoneIDs[2]] * input.BoneWeights[2];
    transform += bones[input.BoneIDs[3]] * input.BoneWeights[3];

    // Bind pose -> animated pose -> world -> clip space
    output.Pos = mul(input.Pos, transform);
    output.Pos = mul(output.Pos, W);
    output.Pos = mul(output.Pos, VP);

    // Normals and tangents follow the same rotation (3x3 part only: no translation),
    // so lighting and normal mapping stay correct as the character moves
    output.Normal = mul(input.Normal, (float3x3) transform);
    output.Normal = mul(output.Normal, (float3x3) W);
    output.Normal = normalize(output.Normal);
    output.Tangent.xyz = mul(input.Tangent.xyz, (float3x3) transform);
    output.Tangent.xyz = mul(output.Tangent.xyz, (float3x3) W);
    output.Tangent.xyz = normalize(output.Tangent.xyz);
    output.Tangent.w = input.Tangent.w; // keep the handedness sign for the TBN in LitPS
    output.TexCoords = input.TexCoords;
    return output;
}