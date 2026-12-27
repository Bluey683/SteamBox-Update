#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.ApplicationModel.Core.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/Windows.System.h>
#include <winrt/Windows.Gaming.Input.h>
#include <winrt/Windows.Storage.h>
#include <winrt/base.h>
#include "CoreWindowRenderer.h"
#include "CoreWindowD3D12Renderer.h"
#include "DiagnosticLog.h"
#include "PerformanceMonitor.h"
#include "SteamGameLibrary.h"
#include "../../tools/user-profile/UserProfile.h"
#include <cwchar>
#include <cstdint>
#include <string>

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
    ULONGLONG m_lastPerformanceLogMs{};
    GamepadButtons m_previousButtons{ GamepadButtons::None };
    unsigned int m_menuSelection{};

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
                OutputDebugStringW(L"SteamBox: D3D12 renderer initialized. The shell menu overlay is currently D3D11-only.\n");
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
            // Keyboard events are retained for Dev Mode debugging.
            (void)args;
        });
    }

    static fire_and_forget InitializeUserProfileAsync()
    {
        steambox::profile::UserProfilePaths paths;
        std::wstring error;
        co_await steambox::profile::CreateXboxUserProfileAsync(paths, error);
        if (!error.empty())
        {
            steambox::diagnostics::Info(error.c_str());
            co_return;
        }

        if (!steambox::profile::ApplyProcessEnvironment(paths, error))
        {
            steambox::diagnostics::Info(error.c_str());
            co_return;
        }
        steambox::diagnostics::Info(L"Xbox UserProfile folders created and process environment configured.");
    }

    void Load(hstring const&)
    {
        InitializeUserProfileAsync();
        ScanSteamGames();
    }

    void ScanSteamGames()
    {
        const auto localPath = Windows::Storage::ApplicationData::Current().LocalFolder().Path();
        const auto scan = steambox::steam::ScanCommonLibrary(std::wstring(localPath.c_str()));
        if (!scan.directoryFound)
        {
            steambox::diagnostics::Info(L"Steam game folder not found in app-local storage: Steam\\SteamClient\\steamapps\\common");
            return;
        }

        wchar_t summary[256]{};
        swprintf_s(summary, L"Steam library scan found %zu game folder(s).\n", scan.games.size());
        OutputDebugStringW(summary);
        for (const auto& game : scan.games)
        {
            const std::wstring line = L"Steam game: " + game.name +
                (game.hasExecutable ? L" [EXE found]\n" : L" [EXE not found]\n");
            OutputDebugStringW(line.c_str());
        }
    }

    static bool IsPressed(GamepadButtons buttons, GamepadButtons button) noexcept
    {
        return (static_cast<std::uint32_t>(buttons) &
            static_cast<std::uint32_t>(button)) != 0;
    }

    void PollController()
    {
        const auto pads = Gamepad::Gamepads();
        if (pads.Size() == 0)
        {
            m_previousButtons = GamepadButtons::None;
            return;
        }

        const auto reading = pads.GetAt(0).GetCurrentReading();
        const GamepadButtons current = reading.Buttons;
        const auto pressedNow = [this, current](GamepadButtons button)
        {
            return IsPressed(current, button) && !IsPressed(m_previousButtons, button);
        };

        if (pressedNow(GamepadButtons::DPadUp))
            m_menuSelection = (m_menuSelection + 3) % 4;
        if (pressedNow(GamepadButtons::DPadDown))
            m_menuSelection = (m_menuSelection + 1) % 4;

        if (pressedNow(GamepadButtons::A))
        {
            switch (m_menuSelection)
            {
            case 0:
                steambox::diagnostics::Info(L"Game Library selected; no game catalog is connected yet.");
                break;
            case 1:
                steambox::diagnostics::Info(L"Steam selected; Steam client startup is not available in this UWP build.");
                break;
            case 2:
                steambox::diagnostics::Info(L"Settings selected.");
                break;
            case 3:
                steambox::diagnostics::Info(L"Diagnostics selected; see debugger output for runtime measurements.");
                break;
            }
        }

        if (m_rendererReady && !m_usingD3D12)
            m_renderer.SetMenuSelection(m_menuSelection);
        m_previousButtons = current;
    }

    void Run()
    {
        m_window.Activate();

        while (m_running)
        {
            m_window.Dispatcher().ProcessEvents(
                CoreProcessEventsOption::ProcessOneAndAllPending);
            PollController();

            const ULONGLONG now = GetTickCount64();
            if (now - m_lastPerformanceLogMs >= 1000)
            {
                m_lastPerformanceLogMs = now;
                steambox::diagnostics::PerformanceSnapshot metrics{};
                m_performance.Sample(metrics);

                wchar_t line[512]{};
                if (metrics.cpuValid)
                {
                    swprintf_s(line, L"SteamBox CPU (process): %.1f%%\n",
                        metrics.processCpuPercent);
                    OutputDebugStringW(line);
                }
                if (metrics.gpuMemoryValid)
                {
                    swprintf_s(line,
                        L"SteamBox GPU (%s): local memory %.1f / %.1f MiB; non-local %.1f / %.1f MiB\n",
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

    void Uninitialize()
    {
        m_performance.Reset();
        m_renderer.Reset();
        m_renderer12.Reset();
    }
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
