#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.ApplicationModel.Core.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/Windows.System.h>
#include <winrt/Windows.Gaming.Input.h>
#include <winrt/base.h>
#include "CoreWindowRenderer.h"

using namespace winrt;
using namespace Windows::ApplicationModel::Core;
using namespace Windows::UI::Core;
using namespace Windows::Gaming::Input;

struct SteamBoxView final : implements<SteamBoxView, IFrameworkView>
{
    CoreWindow m_window{ nullptr };
    bool m_running{ true };
    steambox::graphics::CoreWindowRenderer m_renderer;

    void Initialize(CoreApplicationView const&) {}

    void SetWindow(CoreWindow const& window)
    {
        m_window = window;
        m_renderer.Initialize(m_window);

        m_window.SizeChanged([this](auto const&, auto const&)
        {
            m_renderer.Resize();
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
            m_renderer.Render();
        }
    }

    void Uninitialize() { m_renderer.Reset(); }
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
