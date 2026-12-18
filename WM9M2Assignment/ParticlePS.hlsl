struct PS_INPUT
{
    float4 Pos : SV_POSITION;
    float2 UV : TEXCOORD0;
    float4 Colour : COLOR0;
};

float4 PS(PS_INPUT input) : SV_Target0
{
    float d = length(input.UV);
    float glow = saturate(1.0 - d);
    glow *= glow;
    return float4(input.Colour.rgb * input.Colour.a * glow, 1.0);
}