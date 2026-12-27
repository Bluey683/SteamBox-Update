#pragma once

#include <d3d11_1.h>
#include <dxgi1_3.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/base.h>

namespace steambox::graphics
{
    // UWP CoreWindow-backed Direct3D 11 presentation surface.
    // This owns the host swap chain only; it does not render guest game frames.
    class CoreWindowRenderer final
    {
    public:
        CoreWindowRenderer() noexcept = default;
        CoreWindowRenderer(CoreWindowRenderer const&) = delete;
        CoreWindowRenderer& operator=(CoreWindowRenderer const&) = delete;

        bool Initialize(Windows::UI::Core::CoreWindow const& window) noexcept;
        bool Resize() noexcept;
        bool Render() noexcept;
        HRESULT LastError() const noexcept { return m_lastError; }
        void Reset() noexcept;

    private:
        bool CreateRenderTarget() noexcept;

        winrt::com_ptr<ID3D11Device> m_device;
        winrt::com_ptr<ID3D11DeviceContext> m_context;
        winrt::com_ptr<IDXGISwapChain1> m_swapChain;
        winrt::com_ptr<ID3D11RenderTargetView> m_renderTarget;
        HRESULT m_lastError{ S_OK };
    };
}
