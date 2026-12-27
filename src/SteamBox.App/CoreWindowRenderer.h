#pragma once

#include <d3d11_1.h>
#include <d2d1.h>
#include <dwrite.h>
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

        bool Initialize(winrt::Windows::UI::Core::CoreWindow const& window) noexcept;
        bool Resize() noexcept;
        bool Render() noexcept;
        void SetMenuSelection(unsigned int selection) noexcept { m_menuSelection = selection % 4; }
        void SetVirtualCursor(float x, float y, bool visible, bool leftDown, bool rightDown) noexcept
        {
            m_cursorX = x; m_cursorY = y; m_cursorVisible = visible;
            m_cursorLeftDown = leftDown; m_cursorRightDown = rightDown;
        }
        bool PresentTexture(ID3D11ShaderResourceView* texture,
            RECT const& source, RECT const& destination) noexcept;
        HRESULT LastError() const noexcept { return m_lastError; }
        void Reset() noexcept;

    private:
        bool CreateRenderTarget() noexcept;
        bool CreateTexturePipeline() noexcept;
        bool CreateFpsOverlayTarget() noexcept;
        void DrawFpsOverlay() noexcept;
        void UpdateFpsCounter() noexcept;

        winrt::com_ptr<ID2D1Factory> m_d2dFactory;
        winrt::com_ptr<ID2D1RenderTarget> m_d2dTarget;
        winrt::com_ptr<ID2D1SolidColorBrush> m_overlayBrush;
        winrt::com_ptr<ID2D1SolidColorBrush> m_textBrush;
        winrt::com_ptr<IDWriteFactory> m_writeFactory;
        winrt::com_ptr<IDWriteTextFormat> m_textFormat;
        LARGE_INTEGER m_fpsLastCounter{};
        LARGE_INTEGER m_fpsFrequency{};
        UINT m_fpsFrameCount{};
        float m_fps{};
        unsigned int m_menuSelection{};
        float m_cursorX{ 120.0f };
        float m_cursorY{ 197.0f };
        bool m_cursorVisible{ true };
        bool m_cursorLeftDown{};
        bool m_cursorRightDown{};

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
