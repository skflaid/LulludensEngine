#pragma once
#include <DirectXMath.h>
#include <cstdint>
#include <cstddef>

using namespace DirectX;

// Constant buffer structures matching shader
// HLSL 정렬 규칙에 맞추기 위해 패킹 사용
#pragma pack(push, 16)

struct SkinningConstants {
    XMFLOAT4X4 BoneTransforms[128]; // HLSL과 동일 크기
};

struct SSGITemporalConstants {
    XMFLOAT4X4 gPreviousViewProjection;

    XMFLOAT2 gTemporalRenderTargetSize;
    XMFLOAT2 gTemporalInvRenderTargetSize;

    uint32_t gHistoryValid;
    float gHistoryWeight;
    XMFLOAT2 gTemporalPadding;
};

struct ObjectConstants {
    XMFLOAT4X4 gWorld;
    XMFLOAT4X4 gWorldInvTranspose;
};

struct RenderMaterialConstants {
    XMFLOAT4 gDiffuseAlbedo;
    XMFLOAT3 gFresnelR0;
    float gRoughness;
    XMFLOAT4X4 gMatTransform;
};

struct PassLight {
    XMFLOAT3 Strength;
    float FalloffStart;
    XMFLOAT3 Direction;
    float FalloffEnd;
    XMFLOAT3 Position;
    float SpotPower;
};

struct PassConstants {
    XMFLOAT4X4 gView;
    XMFLOAT4X4 gInvView;
    XMFLOAT4X4 gProj;
    XMFLOAT4X4 gInvProj;
    XMFLOAT4X4 gViewProj;
    XMFLOAT4X4 gInvViewProj;

    XMFLOAT4X4 gShadowView;
    XMFLOAT4X4 gShadowProj;
    XMFLOAT4X4 gShadowViewProj;
    XMFLOAT4X4 gShadowTransform;
    
    XMFLOAT3 gEyePosW;
    float cbPerObjectPad1;
    XMFLOAT2 gRenderTargetSize;
    XMFLOAT2 gInvRenderTargetSize;
    float gNearZ;
    float gFarZ;
    float gTotalTime;
    float gDeltaTime;
    XMFLOAT4 gAmbientLight;

    PassLight gLights[16];
    int gRenderMode;
    int gEnableDenoise;
    float cbPerObjectPad3;
    XMFLOAT2 cbPerObjectPad4;

    alignas(16) XMFLOAT4X4 gShadowViewProjByLight[4];
    XMFLOAT4X4 gShadowTransformByLight[4];
};

static_assert(offsetof(PassConstants, gShadowViewProjByLight) == 1504);
static_assert(offsetof(PassConstants, gShadowTransformByLight) == 1760);

#pragma pack(pop)
