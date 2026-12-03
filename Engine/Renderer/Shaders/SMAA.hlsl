// SMAA 1x integration. The algorithm is in SMAAReference.hlsl (MIT licensed).
cbuffer SMAAMetrics : register(b0)
{
    float4 gSMAAMetrics; // inverse width, inverse height, width, height
};

#define SMAA_HLSL_4
#define SMAA_PRESET_HIGH
#define SMAA_RT_METRICS gSMAAMetrics
#include "SMAAReference.hlsl"

Texture2D gColor : register(t0);
Texture2D gEdges : register(t1);
Texture2D gArea : register(t2);
Texture2D gSearch : register(t3);
Texture2D gWeights : register(t4);

float2 FullscreenUV(uint vertexID)
{
    return float2((vertexID << 1) & 2, vertexID & 2);
}

float4 FullscreenPosition(float2 uv)
{
    return float4(uv.x * 2.0f - 1.0f, 1.0f - uv.y * 2.0f, 0.0f, 1.0f);
}

struct EdgeVertex
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
    float4 offset[3] : TEXCOORD1;
};

EdgeVertex EdgeVS(uint vertexID : SV_VertexID)
{
    EdgeVertex output;
    output.uv = FullscreenUV(vertexID);
    output.position = FullscreenPosition(output.uv);
    SMAAEdgeDetectionVS(output.uv, output.offset);
    return output;
}

float2 EdgePS(EdgeVertex input) : SV_Target
{
    return SMAALumaEdgeDetectionPS(input.uv, input.offset, gColor);
}

struct WeightVertex
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
    float2 pixel : TEXCOORD1;
    float4 offset[3] : TEXCOORD2;
};

WeightVertex WeightVS(uint vertexID : SV_VertexID)
{
    WeightVertex output;
    output.uv = FullscreenUV(vertexID);
    output.position = FullscreenPosition(output.uv);
    SMAABlendingWeightCalculationVS(output.uv, output.pixel, output.offset);
    return output;
}

float4 WeightPS(WeightVertex input) : SV_Target
{
    return SMAABlendingWeightCalculationPS(
        input.uv, input.pixel, input.offset, gEdges, gArea, gSearch,
        float4(0.0f, 0.0f, 0.0f, 0.0f));
}

struct BlendVertex
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
    float4 offset : TEXCOORD1;
};

BlendVertex BlendVS(uint vertexID : SV_VertexID)
{
    BlendVertex output;
    output.uv = FullscreenUV(vertexID);
    output.position = FullscreenPosition(output.uv);
    SMAANeighborhoodBlendingVS(output.uv, output.offset);
    return output;
}

float4 BlendPS(BlendVertex input) : SV_Target
{
    return SMAANeighborhoodBlendingPS(input.uv, input.offset, gColor, gWeights);
}
