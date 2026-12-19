cbuffer hudBuffer
{
    float2 screenSize;
};

struct VS_INPUT
{
    float4 Rect : HUDRECT;
    float4 Colour : HUDCOLOUR;
    uint vertexID : SV_VertexID;
};

struct PS_INPUT
{
    float4 Pos : SV_POSITION;
    float4 Colour : COLOR0;
};

static const float2 corners[6] =
{
    float2(0, 0), float2(1, 0), float2(1, 1),
    float2(0, 0), float2(1, 1), float2(0, 1)
};

PS_INPUT VS(VS_INPUT input)
{
    PS_INPUT output;
    float2 pixel = lerp(input.Rect.xy, input.Rect.zw, corners[input.vertexID]);
    float2 ndc = float2(pixel.x / screenSize.x * 2.0 - 1.0,
                        1.0 - pixel.y / screenSize.y * 2.0);
    output.Pos = float4(ndc, 0.0, 1.0);
    output.Colour = input.Colour;
    return output;
}