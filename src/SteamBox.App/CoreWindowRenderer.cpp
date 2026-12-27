#include "CoreWindowRenderer.h"
#include "DiagnosticLog.h"

#include <cwchar>

#include <array>
#include <d3dcompiler.h>
#include <cstdint>
#include <cstdio>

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
            steambox::diagnostics::Error(L"Graphics initialization step", m_lastError);
            Reset();
            return false;
        }

        com_ptr<IDXGIDevice> dxgiDevice;
        m_lastError = m_device->QueryInterface(__uuidof(IDXGIDevice), dxgiDevice.put_void());
        if (FAILED(m_lastError))
        {
            steambox::diagnostics::Error(L"Graphics initialization step", m_lastError);
            Reset();
            return false;
        }

        com_ptr<IDXGIAdapter> adapter;
        m_lastError = dxgiDevice->GetAdapter(adapter.put());
        if (FAILED(m_lastError))
        {
            steambox::diagnostics::Error(L"Graphics initialization step", m_lastError);
            Reset();
            return false;
        }

        com_ptr<IDXGIFactory2> factory;
        m_lastError = adapter->GetParent(__uuidof(IDXGIFactory2), factory.put_void());
        if (FAILED(m_lastError))
        {
            steambox::diagnostics::Error(L"Graphics initialization step", m_lastError);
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
            steambox::diagnostics::Error(L"Graphics initialization step", m_lastError);
            Reset();
            return false;
        }

        if (!CreateRenderTarget() || !CreateTexturePipeline())
        {
            steambox::diagnostics::Error(L"D3D11 render target / shader pipeline", m_lastError);
            Reset();
            return false;
        }
        D2D1_FACTORY_OPTIONS d2dOptions{};
        m_lastError = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,
            __uuidof(ID2D1Factory), &d2dOptions, m_d2dFactory.put_void());
        if (FAILED(m_lastError)) return false;
        m_lastError = DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,
            __uuidof(IDWriteFactory), m_writeFactory.put_void());
        if (FAILED(m_lastError)) return false;
        m_lastError = m_writeFactory->CreateTextFormat(L"Segoe UI", nullptr,
            DWRITE_FONT_WEIGHT_BOLD, DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL, 22.0f, L"en-US", m_textFormat.put());
        if (FAILED(m_lastError)) return false;
        m_textFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        m_textFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        if (!CreateFpsOverlayTarget()) return false;
        QueryPerformanceFrequency(&m_fpsFrequency);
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
        if (!CreateRenderTarget()) return false;
        return CreateFpsOverlayTarget();
    }


    bool CoreWindowRenderer::CreateTexturePipeline() noexcept
    {
        static constexpr char shader[] = R"(
            cbuffer UvConstants : register(b0) { float4 uvRect; };
            struct VertexOutput { float4 position : SV_POSITION; float2 uv : TEXCOORD0; };
            VertexOutput VSMain(uint vertexId : SV_VertexID)
            {
                VertexOutput output;
                float2 positions[3] = {
                    float2(-1.0, -1.0), float2(-1.0, 3.0), float2(3.0, -1.0)
                };
                float2 texcoords[3] = {
                    float2(0.0, 1.0), float2(0.0, -1.0), float2(2.0, 1.0)
                };
                output.position = float4(positions[vertexId], 0.0, 1.0);
                output.uv = lerp(uvRect.xy, uvRect.zw, texcoords[vertexId]);
                return output;
            }
            Texture2D gameTexture : register(t0);
            SamplerState gameSampler : register(s0);
            float4 PSMain(VertexOutput input) : SV_TARGET
            {
                return gameTexture.Sample(gameSampler, input.uv);
            }
        )";

        com_ptr<ID3DBlob> vertexCode;
        com_ptr<ID3DBlob> pixelCode;
        com_ptr<ID3DBlob> errors;
        m_lastError = D3DCompile(shader, sizeof(shader) - 1, nullptr, nullptr,
            nullptr, "VSMain", "vs_4_0", D3DCOMPILE_ENABLE_STRICTNESS,
            0, vertexCode.put(), errors.put());
        if (FAILED(m_lastError))
            return false;

        errors = nullptr;
        m_lastError = D3DCompile(shader, sizeof(shader) - 1, nullptr, nullptr,
            nullptr, "PSMain", "ps_4_0", D3DCOMPILE_ENABLE_STRICTNESS,
            0, pixelCode.put(), errors.put());
        if (FAILED(m_lastError))
            return false;

        m_lastError = m_device->CreateVertexShader(vertexCode->GetBufferPointer(),
            vertexCode->GetBufferSize(), nullptr, m_vertexShader.put());
        if (FAILED(m_lastError))
            return false;
        m_lastError = m_device->CreatePixelShader(pixelCode->GetBufferPointer(),
            pixelCode->GetBufferSize(), nullptr, m_pixelShader.put());
        if (FAILED(m_lastError))
            return false;

        D3D11_BUFFER_DESC bufferDesc{};
        bufferDesc.ByteWidth = 16;
        bufferDesc.Usage = D3D11_USAGE_DEFAULT;
        bufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        m_lastError = m_device->CreateBuffer(&bufferDesc, nullptr, m_uvConstants.put());
        if (FAILED(m_lastError))
            return false;

        D3D11_SAMPLER_DESC samplerDesc{};
        samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
        samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
        samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;
        m_lastError = m_device->CreateSamplerState(&samplerDesc, m_sampler.put());
        return SUCCEEDED(m_lastError);
    }


    bool CoreWindowRenderer::CreateFpsOverlayTarget() noexcept
    {
        m_d2dTarget = nullptr;
        m_overlayBrush = nullptr;
        if (!m_swapChain || !m_d2dFactory || !m_writeFactory || !m_textFormat)
            return false;

        com_ptr<IDXGISurface> surface;
        m_lastError = m_swapChain->GetBuffer(0, __uuidof(IDXGISurface), surface.put_void());
        if (FAILED(m_lastError)) return false;

        D2D1_RENDER_TARGET_PROPERTIES properties = D2D1::RenderTargetProperties(
            D2D1_RENDER_TARGET_TYPE_DEFAULT,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE));
        m_lastError = m_d2dFactory->CreateDxgiSurfaceRenderTarget(
            surface.get(), &properties, m_d2dTarget.put());
        if (FAILED(m_lastError)) return false;

        m_lastError = m_d2dTarget->CreateSolidColorBrush(
            D2D1::ColorF(0.035f, 0.045f, 0.065f, 0.94f), m_overlayBrush.put());
        if (FAILED(m_lastError)) return false;
        m_lastError = m_d2dTarget->CreateSolidColorBrush(
            D2D1::ColorF(0.45f, 0.95f, 0.62f, 1.0f), m_textBrush.put());
        return SUCCEEDED(m_lastError);
    }

    void CoreWindowRenderer::UpdateFpsCounter() noexcept
    {
        LARGE_INTEGER now{};
        if (!QueryPerformanceCounter(&now)) return;
        if (m_fpsFrequency.QuadPart == 0)
            QueryPerformanceFrequency(&m_fpsFrequency);
        if (m_fpsLastCounter.QuadPart == 0)
        {
            m_fpsLastCounter = now;
            return;
        }

        ++m_fpsFrameCount;
        const double elapsed = static_cast<double>(now.QuadPart - m_fpsLastCounter.QuadPart) /
            static_cast<double>(m_fpsFrequency.QuadPart);
        if (elapsed >= 0.5)
        {
            m_fps = static_cast<float>(m_fpsFrameCount / elapsed);
            m_fpsFrameCount = 0;
            m_fpsLastCounter = now;
        }
    }

    void CoreWindowRenderer::DrawFpsOverlay() noexcept
    {
        if (!m_d2dTarget || !m_overlayBrush || !m_textBrush || !m_textFormat) return;

        wchar_t fpsLabel[64]{};
        swprintf_s(fpsLabel, L"FPS  %.0f", m_fps);

        if (m_context)
        {
            m_context->OMSetRenderTargets(0, nullptr, nullptr);
            m_context->Flush();
        }

        m_d2dTarget->BeginDraw();

        // Console-friendly shell surface. These entries are navigation placeholders,
        // not claims that Steam or desktop games can already be launched.
        m_d2dTarget->FillRectangle(D2D1::RectF(54.0f, 72.0f, 570.0f, 438.0f),
            m_overlayBrush.get());

        const wchar_t* title = L"STEAMBOX";
        m_d2dTarget->DrawText(title, static_cast<UINT32>(wcslen(title)),
            m_textFormat.get(), D2D1::RectF(88.0f, 94.0f, 500.0f, 146.0f),
            m_textBrush.get());

        const wchar_t* items[4] = {
            L"Game Library  (not connected)",
            L"Steam  (runtime not available)",
            L"Settings",
            L"Diagnostics"
        };
        for (unsigned int i = 0; i < 4; ++i)
        {
            wchar_t line[96]{};
            swprintf_s(line, L"%s %s", i == m_menuSelection ? L">" : L" ",
                items[i]);
            const float top = 174.0f + static_cast<float>(i) * 58.0f;
            m_d2dTarget->DrawText(line, static_cast<UINT32>(wcslen(line)),
                m_textFormat.get(), D2D1::RectF(96.0f, top, 530.0f, top + 46.0f),
                m_textBrush.get());
        }

        m_d2dTarget->FillRectangle(D2D1::RectF(18.0f, 18.0f, 164.0f, 62.0f),
            m_overlayBrush.get());
        m_d2dTarget->DrawText(fpsLabel, static_cast<UINT32>(wcslen(fpsLabel)),
            m_textFormat.get(), D2D1::RectF(28.0f, 23.0f, 154.0f, 57.0f),
            m_textBrush.get());

        // App-rendered Windows-style arrow cursor. UWP does not expose global
        // mouse injection here, so this pointer is intentionally confined to SteamBox.
        if (m_cursorVisible)
        {
            const float x = m_cursorX;
            const float y = m_cursorY;
            const D2D1_COLOR_F color = m_cursorLeftDown
                ? D2D1::ColorF(1.0f, 0..72f, 0.20f, 1.0f)
                : (m_cursorRightDown ? D2D1::ColorF(0.35f, 0.75f, 1.0f, 1.0f)
                                     : D2D1::ColorF(D2D1::ColorF::White));
            m_d2dTarget->DrawLine(D2D1::Point2F(x, y), D2D1::Point2F(x + 1.0f, y + 27.0f),
                m_textBrush.get(), 4.0f);
            m_d2dTarget->DrawLine(D2D1::Point2F(x, y), D2D1::Point2F(x + 19.0f, y + 19.0f),
                m_textBrush.get(), 4.0f);
            m_d2dTarget->DrawLine(D2D1::Point2F(x + 19.0f, y + 19.0f), D2D1::Point2F(x + 10.0f, y + 20.0f),
                m_textBrush.get(), 4.0f);
            m_d2dTarget->DrawLine(D2D1::Point2F(x + 10.0f, y + 20.0f), D2D1::Point2F(x + 14.0f, y + 29.0f),
                m_textBrush.get(), 4.0f);
            m_d2dTarget->DrawLine(D2D1::Point2F(x + 14.0f, y + 29.0f), D2D1::Point2F(x + 9.0f, y + 31.0f),
                m_textBrush.get(), 4.0f);
            m_d2dTarget->DrawLine(D2D1::Point2F(x + 9.0f, y + 31.0f), D2D1::Point2F(x + 5.0f, y + 22.0f),
                m_textBrush.get(), 4.0f);
            m_d2dTarget->DrawLine(D2D1::Point2F(x + 5.0f, y + 22.0f), D2D1::Point2F(x, y),
                m_textBrush.get(), 4.0f);
        }

        const HRESULT drawResult = m_d2dTarget->EndDraw();
        if (FAILED(drawResult))
        {
            m_lastError = drawResult;
            m_d2dTarget = nullptr;
            m_overlayBrush = nullptr;
            m_textBrush = nullptr;
        }
    }

    bool CoreWindowRenderer::PresentTexture(ID3D11ShaderResourceView* texture,
        RECT const& source, RECT const& destination) noexcept
    {
        if (!texture || !m_context || !m_swapChain || !m_renderTarget ||
            !m_vertexShader || !m_pixelShader || !m_uvConstants || !m_sampler)
        {
            m_lastError = E_INVALIDARG;
            return false;
        }

        D3D11_TEXTURE2D_DESC textureDesc{};
        com_ptr<ID3D11Resource> resource;
        texture->GetResource(resource.put());
        com_ptr<ID3D11Texture2D> texture2D;
        m_lastError = resource->QueryInterface(__uuidof(ID3D11Texture2D),
            texture2D.put_void());
        if (FAILED(m_lastError))
            return false;
        texture2D->GetDesc(&textureDesc);

        com_ptr<ID3D11Texture2D> backBuffer;
        m_lastError = m_swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D),
            backBuffer.put_void());
        if (FAILED(m_lastError))
            return false;
        D3D11_TEXTURE2D_DESC backDesc{};
        backBuffer->GetDesc(&backDesc);

        const std::int64_t sourceWidth = static_cast<std::int64_t>(source.right) - source.left;
        const std::int64_t sourceHeight = static_cast<std::int64_t>(source.bottom) - source.top;
        const std::int64_t destWidth = static_cast<std::int64_t>(destination.right) - destination.left;
        const std::int64_t destHeight = static_cast<std::int64_t>(destination.bottom) - destination.top;
        if (source.left < 0 || source.top < 0 || sourceWidth <= 0 || sourceHeight <= 0 ||
            static_cast<std::uint64_t>(source.right) > textureDesc.Width ||
            static_cast<std::uint64_t>(source.bottom) > textureDesc.Height ||
            destination.left < 0 || destination.top < 0 || destWidth <= 0 || destHeight <= 0 ||
            static_cast<std::uint64_t>(destination.right) > backDesc.Width ||
            static_cast<std::uint64_t>(destination.bottom) > backDesc.Height)
        {
            m_lastError = E_INVALIDARG;
            return false;
        }

        constexpr FLOAT background[4]{ 0.025f, 0.035f, 0.055f, 1.0f };
        ID3D11RenderTargetView* target = m_renderTarget.get();
        m_context->OMSetRenderTargets(1, &target, nullptr);
        m_context->ClearRenderTargetView(target, background);

        D3D11_VIEWPORT viewport{};
        viewport.TopLeftX = static_cast<FLOAT>(destination.left);
        viewport.TopLeftY = static_cast<FLOAT>(destination.top);
        viewport.Width = static_cast<FLOAT>(destWidth);
        viewport.Height = static_cast<FLOAT>(destHeight);
        viewport.MinDepth = 0.0f;
        viewport.MaxDepth = 1.0f;
        m_context->RSSetViewports(1, &viewport);

        const FLOAT uv[4]{
            static_cast<FLOAT>(source.left) / textureDesc.Width,
            static_cast<FLOAT>(source.top) / textureDesc.Height,
            static_cast<FLOAT>(source.right) / textureDesc.Width,
            static_cast<FLOAT>(source.bottom) / textureDesc.Height
        };
        m_context->UpdateSubresource(m_uvConstants.get(), 0, nullptr, uv, 0, 0);
        m_context->IASetInputLayout(nullptr);
        m_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        m_context->VSSetShader(m_vertexShader.get(), nullptr, 0);
        ID3D11Buffer* constants = m_uvConstants.get();
        m_context->VSSetConstantBuffers(0, 1, &constants);
        m_context->PSSetShader(m_pixelShader.get(), nullptr, 0);
        ID3D11ShaderResourceView* views[]{ texture };
        m_context->PSSetShaderResources(0, 1, views);
        ID3D11SamplerState* sampler = m_sampler.get();
        m_context->PSSetSamplers(0, 1, &sampler);
        m_context->Draw(3, 0);

        ID3D11ShaderResourceView* nullView = nullptr;
        m_context->PSSetShaderResources(0, 1, &nullView);
        m_context->VSSetShader(nullptr, nullptr, 0);
        m_context->PSSetShader(nullptr, nullptr, 0);
        m_lastError = m_swapChain->Present(1, 0);
        return SUCCEEDED(m_lastError);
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
        UpdateFpsCounter();
        DrawFpsOverlay();
        m_lastError = m_swapChain->Present(1, 0);
        return SUCCEEDED(m_lastError);
    }

    void CoreWindowRenderer::Reset() noexcept
    {
        if (m_context)
        {
            m_context->ClearState();
            m_context->Flush();
        }
        m_renderTarget = nullptr;
        m_d2dTarget = nullptr;
        m_overlayBrush = nullptr;
        m_textBrush = nullptr;
        m_textFormat = nullptr;
        m_writeFactory = nullptr;
        m_d2dFactory = nullptr;
        m_uvConstants = nullptr;
        m_sampler = nullptr;
        m_pixelShader = nullptr;
        m_vertexShader = nullptr;
        m_swapChain = nullptr;
        m_context = nullptr;
        m_device = nullptr;
    }
}
