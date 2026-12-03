#pragma once
#include <d3d12.h>
#include <dxgi1_6.h>
#include <DirectXMath.h>
#include <wrl/client.h>
#include <memory>

#include "Renderer/Commands/CommandContext.h"
#include "Resources/GpuTexture.h"

using Microsoft::WRL::ComPtr;
using namespace DirectX;

class RendererCore {
public:
    RendererCore();
    ~RendererCore();

    bool Initialize(HWND hwnd, uint32_t width, uint32_t height);
    void Shutdown();

    void BeginFrame();
    void EndFrame();
    void Present();
    
    // GPU 동기화 - 모든 명령 실행 완료 대기
    void FlushCommandQueue();

    ID3D12Device* GetDevice() const { return m_Device.Get(); }
    ID3D12GraphicsCommandList* GetCommandList() const { return m_CommandList.Get(); }
    ID3D12CommandQueue* GetCommandQueue() const { return m_CommandQueue.Get(); }
    ID3D12CommandAllocator* GetCommandAllocator(UINT index) const { return m_CommandAllocators[index].Get(); }
    CommandContext& GetCommandContext() noexcept { return m_CommandContext; }

    uint32_t GetWidth() const { return m_Width; }
    uint32_t GetHeight() const { return m_Height; }
    uint32_t GetFrameIndex() const { return m_FrameIndex; }
    ID3D12DescriptorHeap* GetRTVHeap() const { return m_RTVHeap.Get(); }
    ID3D12DescriptorHeap* GetDSVHeap() const { return m_DSVHeap.Get(); }
    uint32_t GetRTVDescriptorSize() const { return m_RTVDescriptorSize; }

    // G-Buffer access
    ID3D12Resource* GetGBufferPosition() const { return m_GBufferPosition.Get(); }
    ID3D12Resource* GetGBufferNormal() const { return m_GBufferNormal.Get(); }
    ID3D12Resource* GetGBufferAlbedo() const { return m_GBufferAlbedo.Get(); }
    ID3D12Resource* GetGBufferMaterial() const { return m_GBufferMaterial.Get(); }
    ID3D12DescriptorHeap* GetGBufferRTVHeap() const { return m_GBufferRTVHeap.Get(); }
    ID3D12DescriptorHeap* GetGBufferSRVHeap() const { return m_GBufferSRVHeap.Get(); }
    uint32_t GetGBufferSRVDescriptorSize() const { return m_GBufferSRVDescriptorSize; }
    D3D12_CPU_DESCRIPTOR_HANDLE GetGBufferRTVHandle(int index) const;
    D3D12_CPU_DESCRIPTOR_HANDLE GetGBufferSRVHandle(int index) const;
    GpuTexture& GetSceneColorTexture() noexcept { return m_SceneColor; }
    D3D12_CPU_DESCRIPTOR_HANDLE GetSceneColorRTV() const { return m_SceneColorRTVHeap->GetCPUDescriptorHandleForHeapStart(); }
    ID3D12DescriptorHeap* GetSceneColorSRVHeap() const { return m_SceneColorSRVHeap.Get(); }
    GpuTexture& GetSMAAEdgesTexture() noexcept { return m_SMAAEdges; }
    GpuTexture& GetSMAAWeightsTexture() noexcept { return m_SMAAWeights; }
    D3D12_CPU_DESCRIPTOR_HANDLE GetSMAARTV(UINT index) const;
    ID3D12DescriptorHeap* GetSMAASRVHeap() const { return m_SMAASRVHeap.Get(); }
    void LoadSMAALookupTextures(ID3D12GraphicsCommandList* commandList);

    GpuTexture& GetGBufferPositionTexture() noexcept
    {
        return m_GBufferPosition;
    }

    GpuTexture& GetGBufferNormalTexture() noexcept
    {
        return m_GBufferNormal;
    }

    GpuTexture& GetGBufferAlbedoTexture() noexcept
    {
        return m_GBufferAlbedo;
    }

    GpuTexture& GetGBufferMaterialTexture() noexcept
    {
        return m_GBufferMaterial;
    }

    // SSGI access
    ID3D12Resource* GetSSGIRaw() const noexcept
    {
        return m_SSGIRaw.Get();
    }

    ID3D12Resource* GetSSGIFiltered() const noexcept
    {
        return m_SSGIFiltered.Get();
    }

    ID3D12Resource* GetSSGIPrevious() const noexcept
    {
        return m_SSGIPrevious.Get();
    }

    GpuTexture& GetSSGIRawTexture() noexcept
    {
        return m_SSGIRaw;
    }

    GpuTexture& GetSSGIFilteredTexture() noexcept
    {
        return m_SSGIFiltered;
    }

    GpuTexture& GetSSGIPreviousTexture() noexcept
    {
        return m_SSGIPrevious;
    }

    D3D12_GPU_DESCRIPTOR_HANDLE
        GetSSGIRawSRVHandleFromGBufferHeap() const;

    D3D12_GPU_DESCRIPTOR_HANDLE
        GetSSGIRawUAVHandleFromGBufferHeap() const;

    D3D12_GPU_DESCRIPTOR_HANDLE
        GetSSGIFilteredUAVHandleFromGBufferHeap() const;

    D3D12_GPU_DESCRIPTOR_HANDLE
        GetSSGIPreviousSRVHandleFromGBufferHeap() const;

    static constexpr UINT GetTextureSRVStartIndex() noexcept
    {
        return 10;
    }

private:
    void CreateDevice();
    void CreateCommandQueue();
    void CreateSwapChain(HWND hwnd);
    void CreateRenderTargetViews();
    void CreateDepthStencilBuffer();
    void CreateGBuffer();
    void CreateSceneColor();
    void CreateSMAAResources();
    void CreateSSGIBuffer();
    void CreateFence();

    void WaitForGPU();
    void MoveToNextFrame();

private:
    static const uint32_t FrameCount = 2;

    // Core D3D12 objects
    ComPtr<ID3D12Device> m_Device;
    ComPtr<IDXGIFactory4> m_Factory;
    ComPtr<ID3D12CommandQueue> m_CommandQueue;
    ComPtr<IDXGISwapChain3> m_SwapChain;
    ComPtr<ID3D12CommandAllocator> m_CommandAllocators[FrameCount];
    ComPtr<ID3D12GraphicsCommandList> m_CommandList;
    CommandContext m_CommandContext;

    // Render targets
    ComPtr<ID3D12Resource> m_RenderTargets[FrameCount];
    ComPtr<ID3D12DescriptorHeap> m_RTVHeap;
    uint32_t m_RTVDescriptorSize;

    // Depth stencil
    ComPtr<ID3D12Resource> m_DepthStencil;
    ComPtr<ID3D12DescriptorHeap> m_DSVHeap;

    // G-Buffer
    GpuTexture m_GBufferPosition;
    GpuTexture m_GBufferNormal;
    GpuTexture m_GBufferAlbedo;
    GpuTexture m_GBufferMaterial;
    ComPtr<ID3D12DescriptorHeap> m_GBufferRTVHeap;
    ComPtr<ID3D12DescriptorHeap> m_GBufferSRVHeap;
    uint32_t m_GBufferRTVDescriptorSize;
    uint32_t m_GBufferSRVDescriptorSize;

    // Lighting output, sampled by the final anti-aliasing pass.
    GpuTexture m_SceneColor;
    ComPtr<ID3D12DescriptorHeap> m_SceneColorRTVHeap;
    ComPtr<ID3D12DescriptorHeap> m_SceneColorSRVHeap;

    GpuTexture m_SMAAEdges;
    GpuTexture m_SMAAWeights;
    ComPtr<ID3D12DescriptorHeap> m_SMAARTVHeap;
    ComPtr<ID3D12DescriptorHeap> m_SMAASRVHeap;
    ComPtr<ID3D12Resource> m_SMAAAreaTexture;
    ComPtr<ID3D12Resource> m_SMAASearchTexture;
    ComPtr<ID3D12Resource> m_SMAAAreaUpload;
    ComPtr<ID3D12Resource> m_SMAASearchUpload;

    // SSGI
    GpuTexture m_SSGIRaw;
    GpuTexture m_SSGIFiltered;
    GpuTexture m_SSGIPrevious;

    // Synchronization objects
    ComPtr<ID3D12Fence> m_Fence;
    uint64_t m_FenceValues[FrameCount];
    HANDLE m_FenceEvent;

    uint32_t m_FrameIndex;
    uint32_t m_Width;
    uint32_t m_Height;
};
