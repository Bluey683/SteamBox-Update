#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.ApplicationModel.Core.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/Windows.System.h>
#include <winrt/Windows.Gaming.Input.h>
#include <winrt/base.h>
#include "CoreWindowRenderer.h"
#include "CoreWindowD3D12Renderer.h"
#include "DiagnosticLog.h"
#include "PerformanceMonitor.h"
#include <cwchar>

using namespace winrt;
using namespace Windows::ApplicationModel::Core;
using namespace Windows::UI::Core;
using namespace Windows::Gaming::Input;

struct SteamBoxView final : implements<SteamBoxView, IFrameworkView>
{
    CoreWindow m_window{ nullptr };
    bool m_running{ true };
    steambox::graphics::CoreWindowRenderer m_renderer;
    steambox::graphics::CoreWindowD3D12Renderer m_renderer12;
    bool m_usingD3D12{ false };
    bool m_rendererReady{ false };\n    steambox::diagnostics::PerformanceMonitor m_performance;\n    ULONGLONG m_lastPerformanceLogMs{};

    void Initialize(CoreApplicationView const&) {}

    void SetWindow(CoreWindow const& window)
    {
        m_window = window;\n        m_performance.Initialize();
        if (!m_renderer.Initialize(m_window))
        {
            OutputDebugStringW(L"SteamBox: D3D11 initialization failed; trying D3D12.\n");
            if (m_renderer12.Initialize(m_window))
            {
                m_usingD3D12 = true;
                m_rendererReady = true;
                OutputDebugStringW(L"SteamBox: D3D12 renderer initialized.\n");
            }
            else
            {
                OutputDebugStringW(L"SteamBox: D3D11 and D3D12 initialization both failed.\n");
            }
        }
        else
        {
            m_rendererReady = true;
            OutputDebugStringW(L"SteamBox: D3D11 renderer initialized.\n");
        }

        m_window.SizeChanged([this](auto const&, auto const&)
        {
            if (!m_rendererReady)
                return;
            if (m_usingD3D12)
            {
                if (!m_renderer12.Resize())
                    steambox::diagnostics::Error(L"D3D12 resize", m_renderer12.LastError());
            }
            else if (!m_renderer.Resize())
                steambox::diagnostics::Error(L"D3D11 resize", m_renderer.LastError());
        });

        m_window.Closed([this](auto const&, auto const&)
        {
            m_running = false;
        });

        m_window.KeyDown([](auto const&, KeyEventArgs const& args)
        {
            // Xbox controller navigation will be handled by the input layer.
            // Keyboard events remain useful for Dev Mode testing.
            (void)args;
        });
    }

    void Load(hstring const&) {}

    void Run()
    {
        m_window.Activate();

        while (m_running)
        {
            m_window.Dispatcher().ProcessEvents(
                CoreProcessEventsOption::ProcessOneAndAllPending);
            if (m_rendererReady)
            {
                if (m_usingD3D12)
                {
                    if (!m_renderer12.Render())
                    {
                        steambox::diagnostics::Error(L"D3D12 frame render", m_renderer12.LastError());
                        m_rendererReady = false;
                    }
                }
                else if (!m_renderer.Render())
                {
                    steambox::diagnostics::Error(L"D3D11 frame render", m_renderer.LastError());
                    m_rendererReady = false;
                }
            }
        }
    }

    void Uninitialize() { m_performance.Reset(); m_renderer.Reset(); m_renderer12.Reset(); }
};

struct SteamBoxViewSource final : implements<SteamBoxViewSource, IFrameworkViewSource>
{
    IFrameworkView CreateView()
    {
        return make<SteamBoxView>();
    }
};

int __stdcall wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
    init_apartment(apartment_type::single_threaded);
    CoreApplication::Run(make<SteamBoxViewSource>());
    return 0;
}
