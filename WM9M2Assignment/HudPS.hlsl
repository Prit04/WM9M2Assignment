// ============================================================================
// HudPS.hlsl - HUD pixel shader
// Outputs the rectangle's flat colour. Transparency (alpha) is handled by the
// blend state in HudPSO, which mixes it with what's already on screen.
// ============================================================================
struct PS_INPUT
{
    float4 Pos : SV_POSITION;
    float4 Colour : COLOR0;
};

float4 PS(PS_INPUT input) : SV_Target0
{
    return input.Colour;
}