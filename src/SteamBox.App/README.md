# SteamBox UWP App

Initial native UWP application entry point for Xbox.

- C++/WinRT
- `IFrameworkViewSource` / `IFrameworkView`
- `CoreWindow` event loop
- No XAML, WinUI, WPF, or Windows Desktop target

## Build status

This is the first application skeleton. It has not yet been compiled or tested on an Xbox. The project packaging/signing configuration and logo assets still need to be completed for an installable APPX/MSIX package.

The app currently activates a CoreWindow and pumps its dispatcher. Rendering, controller navigation, game launching, and runtime services are subsequent modules.

## JIT memory foundation

The app now includes `JitRuntime.h/.cpp`, a small W^X executable-memory manager for
native JIT backends:

- Allocates writable memory with `VirtualAlloc(PAGE_READWRITE)`.
- Emits/copies code while the region is writable.
- Seals the region as read + execute with `VirtualProtect(PAGE_EXECUTE_READ)`.
- Flushes the instruction cache before the region is marked executable.
- Provides `JitMemory::IsSupported()` so the app can detect a platform denial and
  fall back instead of assuming JIT is available.

This is only the memory-management foundation. It does not include a bytecode compiler,
CPU emulator, x86 translator, or game launcher integration. Xbox/UWP policy and runtime
mitigations may reject executable-memory transitions; this code does not bypass them.
A real Xbox build and runtime test are still required.
