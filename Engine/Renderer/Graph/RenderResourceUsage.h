#pragma once

enum class RenderResource
{
    ShadowMap,

    GBufferPosition,
    GBufferNormal,
    GBufferAlbedo,
    GBufferMaterial,
    SceneDepth,

    SSGIRaw,
    SSGIFiltered,
    SSGIPrevious,

    SceneColor,
    SMAAEdges,
    SMAAWeights,

    BackBuffer
};

enum class RenderResourceUsage
{
    ShaderReadPixel,
    ShaderReadCompute,

    RenderTarget,
    DepthWrite,
    DepthRead,

    UnorderedAccess,

    CopySource,
    CopyDestination,

    Present
};

struct ResourceUsage
{
    RenderResource resource;
    RenderResourceUsage usage;
};
