// ============================================================================
// ParticlePS.hlsl - particle pixel shader (muzzle flash, sparks, blood, dust)
// Each particle is a camera-facing quad with UV from -1 to 1 (centre = 0,0).
// Instead of a texture, a soft round glow is computed from the distance to the centre.
// Drawn with ADDITIVE blending (the particle PSO), so the output colour is
// added to what's behind it: overlapping particles get brighter, black adds nothing,
// and no back-to-front sorting is needed.
// ============================================================================
struct PS_INPUT
{
    float4 Pos : SV_POSITION;
    float2 UV : TEXCOORD0; // -1..1 across the quad
    float4 Colour : COLOR0; // rgb colour, a = fade (life remaining)
};

float4 PS(PS_INPUT input) : SV_Target0
{
    // Distance from the centre: 0 at the middle, 1 at the edge of the circle, > 1 in the corners
    float d = length(input.UV);

    // 1 at the centre fading to 0 at the edge (corners clamp to 0, so the quad looks round)
    float glow = saturate(1.0 - d);
    glow *= glow; // squared: a bright core with a soft falloff

    // With additive blending, fading = darkening the colour, so alpha is multiplied
    // into rgb here; the output alpha isn't used by the blend
    return float4(input.Colour.rgb * input.Colour.a * glow, 1.0);
}