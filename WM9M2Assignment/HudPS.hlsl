struct PS_INPUT
{
    float4 Pos : SV_POSITION;
    float4 Colour : COLOR0;
};

float4 PS(PS_INPUT input) : SV_Target0
{
    return input.Colour;
}