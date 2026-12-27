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
        // Draws a caller-provided D3D11 texture into a pixel-space destination.
        // Source is a pixel-space rectangle within the texture.
        bool PresentTexture(ID3D11ShaderResourceView* texture,
            RECT const& source, RECT const& destination) noexcept;
        HRESULT LastError() const noexcept { return m_lastError; }
        void Reset() noexcept;

    private:
        bool CreateRenderTarget() noexcept;
        bool CreateTexturePipeline() noexcept;

        winrt::com_ptr<ID3D11Device> m_device;
        winrt::com_ptr<ID3D11DeviceContext> m_context;
        winrt::com_ptr<IDXGISwapChain1> m_swapChain;
        winrt::com_ptr<ID3D11RenderTargetView> m_renderTarget;
        winrt::com_ptr<ID3D11VertexShader> m_vertexShader;
        winrt::com_ptr<ID3D11PixelShader> m_pixelShader;
        winrt::com_ptr<ID3D11SamplerState> m_sampler;
        winrt::com_ptr<ID3D11Buffer> m_uvConstants;
        HRESULT m_lastError{ S_OK };
    };
}
