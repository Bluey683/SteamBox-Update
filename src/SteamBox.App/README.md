# SteamBox UWP App

Initial native UWP application entry point for Xbox.

- C++/WinRT
- `IFrameworkViewSource` / `IFrameworkView`
- `CoreWindow` event loop
- No XAML, WinUI, WPF, or Windows Desktop target

## Build status

This is the first application skeleton. It has not yet been compiled or tested on an Xbox. The project packaging/signing configuration and logo assets still need to be completed for an installable APPX/MSIX package.

The app currently activates a CoreWindow and pumps its dispatcher. Rendering, controller navigation, game launching, and runtime services are subsequent modules.
