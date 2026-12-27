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
#include <cwchar>\n#include <cstdint>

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
    bool m_rendererReady{ false };
    steambox::diagnostics::PerformanceMonitor m_performance;
    ULONGLONG m_lastPerformanceLogMs{};\n    GamepadButtons m_previousButtons{ GamepadButtons::None };\n    unsigned int m_menuSelection{};

    void Initialize(CoreApplicationView const&) {}

    void SetWindow(CoreWindow const& window)
    {
        m_window = window;
        m_performance.Initialize();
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

    void Load(hstring const&) {}\n\n    static bool IsPressed(GamepadButtons buttons, GamepadButtons button) noexcept\n    {\n        return (static_cast<std::uint32_t>(buttons) &\n            static_cast<std::uint32_t>(button)) != 0;\n    }\n\n    void PollController()\n    {\n        const auto pads = Gamepad::Gamepads();\n        if (pads.Size() == 0)\n        {\n            m_previousButtons = GamepadButtons::None;\n            return;\n        }\n\n        const auto reading = pads.GetAt(0).GetCurrentReading();\n        const GamepadButtons current = reading.Buttons;\n        const auto pressedNow = [this, current](GamepadButtons button)\n        {\n            return IsPressed(current, button) && !IsPressed(m_previousButtons, button);\n        };\n\n        if (pressedNow(GamepadButtons::DPadUp))\n            m_menuSelection = (m_menuSelection + 3) % 4;\n        if (pressedNow(GamepadButtons::DPadDown))\n            m_menuSelection = (m_menuSelection + 1) % 4;\n\n        if (pressedNow(GamepadButtons::A))\n        {\n            switch (m_menuSelection)\n            {\n            case 0: steambox::diagnostics::Info(L"Game Library selected; no game catalog is connected yet."); break;\n            case 1: steambox::diagnostics::Info(L"Steam selected; Steam client startup is not available in this UWP build."); break;\n            case 2: steambox::diagnostics::Info(L"Settings selected."); break;\n            case 3: steambox::diagnostics::Info(L"Diagnostics selected; see debugger output for runtime measurements."); break;\n            }\n        }\n\n        if (m_rendererReady && !m_usingD3D12)\n            m_renderer.SetMenuSelection(m_menuSelection);\n        m_previousButtons = current;\n    }

    void Run()
    {
        m_window.Activate();

        while (m_running)
        {
            m_window.Dispatcher().ProcessEvents(
                CoreProcessEventsOption::ProcessOneAndAllPending);

            const ULONGLONG now = GetTickCount64();
            if (now - m_lastPerformanceLogMs >= 1000)
            {
                m_lastPerformanceLogMs = now;
                steambox::diagnostics::PerformanceSnapshot metrics{};
                m_performance.Sample(metrics);

                wchar_t line[512]{};
                if (metrics.cpuValid)
                {
                    swprintf_s(line, L"SteamBox CPU (process): %.1f%%\\n",
                        metrics.processCpuPercent);
                    OutputDebugStringW(line);
                }
                if (metrics.gpuMemoryValid)
                {
                    swprintf_s(line,
                        L"SteamBox GPU (%s): local memory %.1f / %.1f MiB; non-local %.1f / %.1f MiB\\n",
                        metrics.gpuAdapterName.c_str(),
                        metrics.gpuLocalUsageBytes / 1048576.0,
                        metrics.gpuLocalBudgetBytes / 1048576.0,
                        metrics.gpuNonLocalUsageBytes / 1048576.0,
                        metrics.gpuNonLocalBudgetBytes / 1048576.0);
                    OutputDebugStringW(line);
                }
            }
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
