#include "CoreWindowRenderer.h"

#include <array>

using namespace winrt;
using namespace Windows::UI::Core;

namespace steambox::graphics
{
    bool CoreWindowRenderer::Initialize(CoreWindow const& window) noexcept
    {
        Reset();
        if (!window)
        {
            m_lastError = E_INVALIDARG;
            return false;
        }

        constexpr std::array<D3D_FEATURE_LEVEL, 4> levels{
            D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0,
            D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0
        };
        D3D_FEATURE_LEVEL obtained{};
        UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;

        m_lastError = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE,
            nullptr, flags, levels.data(), static_cast<UINT>(levels.size()),
            D3D11_SDK_VERSION, m_device.put(), &obtained, m_context.put());

        if (m_lastError == E_INVALIDARG)
        {
            m_device = nullptr;
            m_context = nullptr;
            m_lastError = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE,
                nullptr, flags, levels.data() + 1,
                static_cast<UINT>(levels.size() - 1), D3D11_SDK_VERSION,
                m_device.put(), &obtained, m_context.put());
        }
        if (FAILED(m_lastError))
        {
            Reset();
            return false;
        }

        com_ptr<IDXGIDevice> dxgiDevice;
        m_lastError = m_device->QueryInterface(__uuidof(IDXGIDevice), dxgiDevice.put_void());
        if (FAILED(m_lastError))
        {
            Reset();
            return false;
        }

        com_ptr<IDXGIAdapter> adapter;
        m_lastError = dxgiDevice->GetAdapter(adapter.put());
        if (FAILED(m_lastError))
        {
            Reset();
            return false;
        }

        com_ptr<IDXGIFactory2> factory;
        m_lastError = adapter->GetParent(__uuidof(IDXGIFactory2), factory.put_void());
        if (FAILED(m_lastError))
        {
            Reset();
            return false;
        }

        DXGI_SWAP_CHAIN_DESC1 desc{};
        desc.Width = 0;
        desc.Height = 0;
        desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        desc.Stereo = FALSE;
        desc.SampleDesc.Count = 1;
        desc.SampleDesc.Quality = 0;
        desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        desc.BufferCount = 2;
        desc.Scaling = DXGI_SCALING_STRETCH;
        desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
        desc.AlphaMode = DXGI_ALPHA_MODE_IGNORE;
        desc.Flags = 0;

        m_lastError = factory->CreateSwapChainForCoreWindow(m_device.get(),
            get_unknown(window), &desc, nullptr, m_swapChain.put());
        if (FAILED(m_lastError))
        {
            Reset();
            return false;
        }

        if (!CreateRenderTarget())
        {
            Reset();
            return false;
        }
        return true;
    }

    bool CoreWindowRenderer::CreateRenderTarget() noexcept
    {
        m_renderTarget = nullptr;
        if (!m_swapChain || !m_device)
        {
            m_lastError = E_FAIL;
            return false;
        }

        com_ptr<ID3D11Texture2D> backBuffer;
        m_lastError = m_swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D),
            backBuffer.put_void());
        if (FAILED(m_lastError))
            return false;

        m_lastError = m_device->CreateRenderTargetView(backBuffer.get(),
            nullptr, m_renderTarget.put());
        return SUCCEEDED(m_lastError);
    }

    bool CoreWindowRenderer::Resize() noexcept
    {
        if (!m_swapChain || !m_context)
        {
            m_lastError = E_FAIL;
            return false;
        }

        m_context->OMSetRenderTargets(0, nullptr, nullptr);
        m_renderTarget = nullptr;
        m_lastError = m_swapChain->ResizeBuffers(0, 0, 0,
            DXGI_FORMAT_UNKNOWN, 0);
        if (FAILED(m_lastError))
            return false;
        return CreateRenderTarget();
    }

    bool CoreWindowRenderer::Render() noexcept
    {
        if (!m_context || !m_swapChain || !m_renderTarget)
        {
            m_lastError = E_FAIL;
            return false;
        }

        constexpr FLOAT background[4]{ 0.025f, 0.035f, 0.055f, 1.0f };
        ID3D11RenderTargetView* target = m_renderTarget.get();
        m_context->OMSetRenderTargets(1, &target, nullptr);
        m_context->ClearRenderTargetView(target, background);
        m_lastError = m_swapChain->Present(1, 0);
        return SUCCEEDED(m_lastError);
    }

    void CoreWindowRenderer::Reset() noexcept
    {
        m_renderTarget = nullptr;
        m_swapChain = nullptr;
        m_context = nullptr;
        m_device = nullptr;
    }
}
