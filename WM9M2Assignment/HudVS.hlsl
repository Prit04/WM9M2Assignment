// ============================================================================
// HudVS.hlsl - HUD vertex shader
// No vertex buffer: each instance is one rectangle (HudRect in HUD.h), and the
// 6 vertices of its two triangles are generated from SV_VertexID.
// Pixel coordinates (origin top-left, y down) are converted to NDC (-1..1, y up).
// ============================================================================
cbuffer hudBuffer
{
    float2 screenSize; // window width and height in pixels
};

struct VS_INPUT
{
    float4 Rect : HUDRECT; // per instance: x0, y0, x1, y1 in pixels
    float4 Colour : HUDCOLOUR; // per instance: RGBA
    uint vertexID : SV_VertexID; // 0..5 within this instance
};

struct PS_INPUT
{
    float4 Pos : SV_POSITION;
    float4 Colour : COLOR0;
};

// Two triangles making a unit square: (0,0) = top-left corner of the rect, (1,1) = bottom-right
static const float2 corners[6] =
{
    float2(0, 0), float2(1, 0), float2(1, 1),
    float2(0, 0), float2(1, 1), float2(0, 1)
};

PS_INPUT VS(VS_INPUT input)
{
    PS_INPUT output;

    // Pick this vertex's corner of the rectangle in pixels
    float2 pixel = lerp(input.Rect.xy, input.Rect.zw, corners[input.vertexID]);

    // Pixels -> NDC: x 0..W maps to -1..1; y is flipped because screen y goes down but NDC y goes up
    float2 ndc = float2(pixel.x / screenSize.x * 2.0 - 1.0,
                        1.0 - pixel.y / screenSize.y * 2.0);

    // z = 0, w = 1: no perspective, effectively an orthographic projection
    output.Pos = float4(ndc, 0.0, 1.0);
    output.Colour = input.Colour;
    return output;
}