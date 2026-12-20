// ============================================================================
// NormalPS.hlsl - debug pixel shader: colours a surface by its normal
// Used with StaticVS.hlsl for the untextured debug cubes (collision box view).
// Each face gets a colour from the direction it faces (x -> red, y -> green,
// z -> blue), so the shape of a box reads clearly without textures or lighting.
// ============================================================================
struct PS_INPUT
{
    float4 Pos : SV_POSITION;
    float3 Normal : NORMAL;
    float4 Tangent : TANGENT; // unused, but must match StaticVS's output
    float2 TexCoords : TEXCOORD; // unused
};

float4 PS(PS_INPUT input) : SV_Target0
{
    // abs() so opposite faces (+x and -x) get the same colour; 0.9 keeps it from being fully saturated
    return float4(abs(normalize(input.Normal)) * 0.9f, 1.0);
}