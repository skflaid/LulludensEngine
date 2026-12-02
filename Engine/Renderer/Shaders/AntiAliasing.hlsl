Texture2D gSceneColor : register(t0);
SamplerState gLinearClamp : register(s0);

struct VertexOut
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};

VertexOut VS(uint vertexID : SV_VertexID)
{
    VertexOut output;
    output.uv = float2((vertexID << 1) & 2, vertexID & 2);
    output.position = float4(
        output.uv.x * 2.0f - 1.0f,
        1.0f - output.uv.y * 2.0f,
        0.0f, 1.0f);
    return output;
}

float4 CopyPS(VertexOut input) : SV_Target
{
    return gSceneColor.SampleLevel(gLinearClamp, input.uv, 0);
}

float Luma(float3 color)
{
    return dot(color, float3(0.299f, 0.587f, 0.114f));
}

float4 FXAAPS(VertexOut input) : SV_Target
{
    uint width, height;
    gSceneColor.GetDimensions(width, height);
    float2 texel = 1.0f / float2(width, height);
    float2 uv = input.uv;

    float3 rgbNW = gSceneColor.SampleLevel(gLinearClamp, uv + texel * float2(-1, -1), 0).rgb;
    float3 rgbNE = gSceneColor.SampleLevel(gLinearClamp, uv + texel * float2( 1, -1), 0).rgb;
    float3 rgbSW = gSceneColor.SampleLevel(gLinearClamp, uv + texel * float2(-1,  1), 0).rgb;
    float3 rgbSE = gSceneColor.SampleLevel(gLinearClamp, uv + texel * float2( 1,  1), 0).rgb;
    float4 center = gSceneColor.SampleLevel(gLinearClamp, uv, 0);
    float3 rgbM = center.rgb;

    float lumaNW = Luma(rgbNW);
    float lumaNE = Luma(rgbNE);
    float lumaSW = Luma(rgbSW);
    float lumaSE = Luma(rgbSE);
    float lumaM = Luma(rgbM);
    float lumaMin = min(lumaM, min(min(lumaNW, lumaNE), min(lumaSW, lumaSE)));
    float lumaMax = max(lumaM, max(max(lumaNW, lumaNE), max(lumaSW, lumaSE)));

    // Avoid softening flat areas and low-contrast texture detail.
    if (lumaMax - lumaMin < max(0.0312f, lumaMax * 0.125f))
        return center;

    float2 direction;
    direction.x = -((lumaNW + lumaNE) - (lumaSW + lumaSE));
    direction.y = (lumaNW + lumaSW) - (lumaNE + lumaSE);
    float reduction = max(
        (lumaNW + lumaNE + lumaSW + lumaSE) * (0.25f * 0.125f),
        1.0f / 128.0f);
    direction = clamp(direction / (min(abs(direction.x), abs(direction.y)) + reduction),
        -8.0f, 8.0f) * texel;

    float3 sampleA = 0.5f * (
        gSceneColor.SampleLevel(gLinearClamp, uv + direction * (1.0f / 3.0f - 0.5f), 0).rgb +
        gSceneColor.SampleLevel(gLinearClamp, uv + direction * (2.0f / 3.0f - 0.5f), 0).rgb);
    float3 sampleB = sampleA * 0.5f + 0.25f * (
        gSceneColor.SampleLevel(gLinearClamp, uv + direction * -0.5f, 0).rgb +
        gSceneColor.SampleLevel(gLinearClamp, uv + direction *  0.5f, 0).rgb);
    float lumaB = Luma(sampleB);
    return float4(lumaB < lumaMin || lumaB > lumaMax ? sampleA : sampleB, center.a);
}
