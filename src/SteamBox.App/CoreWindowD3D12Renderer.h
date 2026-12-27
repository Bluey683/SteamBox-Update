#pragma once

#include <d3d12.h>
#include <dxgi1_4.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/base.h>

#include <array>
#include <cstdint>

namespace steambox::graphics
{
    // Optional Direct3D 12 CoreWindow backend. This currently clears/presents
    // the app surface; it does not execute or capture a guest game.
    class CoreWindowD3D12Renderer final
    {
    public:
        CoreWindowD3D12Renderer() noexcept = default;
        CoreWindowD3D12Renderer(CoreWindowD3D12Renderer const&) = delete;
        CoreWindowD3D12Renderer& operator=(CoreWindowD3D12Renderer const&) = delete;
        ~CoreWindowD3D12Renderer();

        bool Initialize(winrt::Windows::UI::Core::CoreWindow const& window) noexcept;
        bool Resize() noexcept;
        bool Render() noexcept;
        HRESULT LastError() const noexcept { return m_lastError; }
        void Reset() noexcept;

    private:
        static constexpr UINT FrameCount = 2;
        struct Frame
        {
            winrt::com_ptr<ID3D12CommandAllocator> allocator;
            winrt::com_ptr<ID3D12Resource> backBuffer;
            UINT64 fenceValue{};
        };

        bool CreateRenderTargets() noexcept;
        bool WaitForFrame(Frame& frame) noexcept;
        bool WaitForGpu() noexcept;

        winrt::com_ptr<ID3D12Device> m_device;
        winrt::com_ptr<ID3D12CommandQueue> m_queue;
        winrt::com_ptr<IDXGISwapChain3> m_swapChain;
        winrt::com_ptr<ID3D12GraphicsCommandList> m_commandList;
        winrt::com_ptr<ID3D12DescriptorHeap> m_rtvHeap;
        winrt::com_ptr<ID3D12Fence> m_fence;
        std::array<Frame, FrameCount> m_frames{};
        UINT m_rtvDescriptorSize{};
        UINT m_frameIndex{};
        UINT64 m_nextFenceValue{ 1 };
        HANDLE m_fenceEvent{};
        HRESULT m_lastError{ S_OK };
    };
}
