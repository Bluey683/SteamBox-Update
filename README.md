# SteamBox-Update

A rebuild and update of the Steam Box project for Xbox, originally associated with LeeHinze.

> **Status: experimental native UWP prototype.** The app shell, CoreWindow rendering, initial controller navigation, UserProfile setup, diagnostics, and PE inspection foundations are present. The project has not yet been confirmed by a complete Xbox-targeted build or console test; Steam/game launching is not implemented.

## Goal

Research and develop a solution for running compatible PC games on Xbox, with a console-friendly interface and centralized game management.

The project will be rebuilt gradually, preserving credit to the original work while updating its architecture based on testing on Xbox.

## Compatibility goals

### Steam

- Investigate and fix Steam client startup.
- Evaluate sign-in, connectivity, and the operation of required services.
- Plan game installation, updates, file verification, and uninstallation through the Steam library.
- Display download progress and storage usage.

Installing games depends on the Steam client and its required components working in the Xbox runtime environment. This has not yet been validated and is not a guaranteed feature.

### Executable formats and architectures

SteamBox includes an initial standalone PE inspector at `tools/pe-inspector`. It reads Windows Portable Executable headers and reports:

- **PE32:** the 32-bit optional-header format.
- **PE32+:** the 64-bit optional-header format (often informally called PE64).
- **Machine type:** x86, x64 (AMD64), ARM, ARMv7 (ARMNT), and ARM64 where identified.
- Invalid, truncated, or unsupported PE headers.

PE32/PE32+ describes the optional-header format; the COFF machine field identifies the target architecture. The two must be checked together. Detection does not load or execute the file and does not prove Xbox compatibility. The inspector is not yet integrated into the SteamBox launcher.

The Xbox package is currently configured for x64. Supporting detection of PE32 or PE32+ does not automatically make every architecture executable: x86 games may need a compatible execution or translation layer, and ARM binaries are not assumed to be supported.

#### Build the PE inspector

Requires CMake and a C++17 compiler.

```sh
cmake -S tools/pe-inspector -B build/pe-inspector
cmake --build build/pe-inspector --config Release
```

Run it with a Windows executable or DLL path:

```sh
pe-inspector path/to/game.exe
```

The executable output location depends on the generator and build configuration.

### Game engines and technologies

Compatibility will be evaluated on a per-game basis, considering the game version, executable format, architecture, dependencies, and graphics APIs — not just the engine name.

**3D**
- Unreal Engine 3, 4, and 5
- Unity
- Godot
- CryEngine
- Open 3D Engine (O3DE)
- Source Engine
- id Tech
- Torque3D (including investigation of BeamNG.drive)

**2D and cross-platform**
- GameMaker
- RPG Maker
- Construct
- Defold
- Cocos2d-x
- MonoGame
- SDL

These engines are research targets, not a promise of universal compatibility.

### Windows-compatible UserProfile

- A Windows-style per-user directory tree for games that expect `USERPROFILE`, `AppData\Local`, `AppData\LocalLow`, `AppData\Roaming`, `Documents`, `Saved Games`, `Desktop`, and other known folders.
- Map these paths into SteamBox's writable package storage instead of assuming access to the real Xbox/Windows user profile.
- Provide compatible environment variables and, if technically possible, known-folder/path translation.
- Create directories before launching games and keep per-game data in the expected locations.

This is a compatibility directory layout, **not** a player selector or a real Windows account. Xbox UWP filesystem and API restrictions mean the mapping must be validated on-console; creating folders alone does not guarantee every game can use them.

See [Windows-compatible UserProfile design](docs/USER-PROFILE.md) and the [Xbox UWP runtime helper](tools/user-profile/README.md). An initial Xbox-specific helper is present, but it is not yet integrated into SteamBox's app/game launcher or tested on a console.



### x86-to-x64 thunk planning

- `src/SteamBox.App/X86ThunkPlan.h/.cpp` builds a per-signature marshalling plan from x86 calling-convention metadata to the Windows x64 argument locations (RCX, RDX, R8, R9, then stack).
- The first supported value classes are 32-bit integers and 32-bit guest pointers. Floating-point values, aggregates, vector arguments, hidden return buffers, and variadic signatures other than cdecl are rejected.
- The plan records guest stack cleanup rules and the x64 shadow-space/stack layout. Callers must still provide a safe guest-memory reader, pointer translation, register/context handling, return-value conversion, and executable-code backend.
- **This does not emit machine code or execute x86 functions.** It is metadata for a future thunk backend; it does not make PE32 games runnable on Xbox. Compile and device validation are still required.

### x86 calling-convention call plans

- `src/SteamBox.App/X86CallPlan.h/.cpp` adds metadata for x86 `cdecl`, `stdcall`, `thiscall`, and `fastcall` calls.
- Describes register argument locations (ECX/EDX), number of stack arguments, stack byte count, and caller-versus-callee stack cleanup.
- Variadic signatures are accepted only as `cdecl`; argument counts are bounded to avoid stack-size overflow.
- This is a planning helper, not an executable thunk or CPU emulator. The simplified register assignment does not inspect argument types and must be refined for real compiler-specific ABI edge cases before running games.

### Guest ABI classification

- `src/SteamBox.App/GuestAbi.h/.cpp` classifies validated PE images by format and COFF machine type.
- PE32+ x64 is identified as the Windows x64 ABI family (8-byte pointers, 16-byte stack alignment) and marked as native-host-callable at the ABI level only.
- PE32 x86 is marked as requiring an x86 translator/thunk layer. The code deliberately does not guess whether an individual function uses cdecl, stdcall, thiscall, or fastcall; that convention must come from explicit per-function metadata.
- ARM/ARM64 and mismatched PE format/machine combinations are not treated as supported.
- This is metadata/classification only. It does not generate call stubs, translate instructions, switch CPU modes, or make x86 code executable on Xbox. The existing import shims remain native x64 entry points until a real guest-call bridge is implemented and tested.

### Win32 API shim registry

- `src/SteamBox.App/Win32ApiRegistry.h/.cpp` provides an explicit allowlist for guest-callable compatibility shims.
- Register a module/function name or ordinal with a guest thunk address, then pass `Win32ApiRegistry::ResolveCallback` and the registry instance to `ResolveImports`.
- Module names are matched case-insensitively. Duplicate registrations and zero addresses are rejected.
- The registry does **not** load Windows DLLs, call `LoadLibrary`/`GetProcAddress`, or implement Win32 APIs by itself. Only addresses supplied by the runtime are eligible.
- No `KERNEL32.dll`, `USER32.dll`, `ADVAPI32.dll`, or `SHELL32.dll` functions are registered by default. Each shim must be implemented and validated for the Xbox UWP environment before use.

### Initial KERNEL32 memory and error shims

- `src/SteamBox.App/Kernel32MemoryShims.h/.cpp` adds opt-in wrappers for `GetProcessHeap`, `HeapAlloc`, `HeapFree`, `HeapReAlloc`, `HeapSize`, `VirtualAlloc`, `VirtualFree`, `VirtualProtect`, `GetLastError`, and `SetLastError`.
- Register them with `steambox::win32::RegisterKernel32MemoryShims(registry)`; the resulting addresses can be used by the PE import resolver.
- Heap flags are deliberately restricted to `HEAP_ZERO_MEMORY` for allocation/reallocation and zero for free/size.
- **x64 only:** these are native x64 ABI entry points, not x86 guest thunks. The wrappers use the app's process heap; they do not isolate game memory.
- Virtual-memory wrappers accept only reserve/commit allocation and release/decommit free operations. Only non-executable page protections are accepted by these import shims; executable-memory requests are rejected until Xbox policy is verified. This remains a small compatibility subset: host API availability and AppContainer policy must be verified on-device. No file, process, or thread APIs are implemented yet.


### Win32 HWND compatibility foundation

- `src/SteamBox.App/WindowRegistry.h/.cpp` provides an internal registry of opaque virtual `HWND` handles for compatibility layers.
- Supports creating/destroying virtual windows, visibility state, handle validation, and client/window rectangle queries.
- Virtual handles are identifiers only: they are never dereferenced or passed to USER32. This does not create desktop windows and does not yet implement imported `CreateWindowExW`, `ShowWindow`, `DestroyWindow`, `DefWindowProcW`, or the Win32 message queue.
- The intended Xbox integration is to associate the primary virtual window with the app's existing `CoreWindow` and route permitted drawing/input through that surface. Independent top-level Win32 windows are not assumed to be available in UWP.
- This is an initial x64-oriented foundation; it is not yet connected to the PE import resolver or the app's `CoreWindow`, and requires compilation and Xbox validation.

### WinRT runtime bridge

- `src/SteamBox.App/WinRTRuntime.h/.cpp` adds opt-in native x64 ABI shims for `RoInitialize`, `RoUninitialize`, `RoGetActivationFactory`, `RoActivateInstance`, `WindowsCreateString`, `WindowsDeleteString`, `WindowsGetStringRawBuffer`, `WindowsDuplicateString`, `WindowsStringHasEmbeddedNull`, and `WindowsCompareStringOrdinal`.
- Registers the exact `combase.dll` and WinRT API-set module names used by these core activation/string functions. The PE import resolver does not implement general API-set forwarding; other contract DLLs still need explicit handling.
- The wrappers expose the host Windows Runtime activation system. They do not emulate WinRT classes, guarantee that a requested runtime class is available, or bypass UWP capabilities/AppContainer restrictions.
- COM interfaces and activation factories are native host objects; this bridge is x64-only and requires compatible ABI use. Apartment initialization must be balanced by the caller, and objects must be released using normal COM rules.
- The activation path returns native `IInspectable`/COM interfaces using the platform ABI; interface vtables (`QueryInterface`, `AddRef`, `Release`, `GetIids`, `GetRuntimeClassName`, and `GetTrustLevel`) are supplied by the activated objects rather than registered as DLL imports. This is an initial bridge, not full WinRT compatibility. Xbox device validation is still required.

### Mod loaders

- **BepInEx:** planned per-game investigation for Unity Mono, Unity IL2CPP, and supported .NET-based games.
- Detect the game's runtime and PE architecture before selecting a matching BepInEx distribution.
- Provide backup, installation confirmation, logs, and rollback.
- Xbox UWP/Dev Mode compatibility is unverified; no BepInEx loader is currently bundled or integrated.

See [BepInEx integration plan](docs/BEPINEX.md).

## Planned features

- TV-friendly interface and navigation with an Xbox controller.
- Controller, keyboard, and mouse support when available.
- Game library and management.
- Storage and file management.
- Logs and diagnostic reports.
- PE format, machine architecture, and dependency detection.
- Compatibility testing per game and graphics API.
- Per-game mod-loader setup where technically supported.

## Compatibility and limitations

The Xbox environment has its own restrictions on execution, permissions, memory, storage, and API access. Traditional Windows games may depend on services, drivers, anti-cheat systems, launchers, or operating system features that are unavailable in this environment.

DirectX 9, DirectX 11, DirectX 12, Vulkan, and OpenGL will be evaluated according to what the environment actually allows. Having an API or translation layer available does not guarantee that a game will work.

Advanced Unreal Engine 5 features such as Nanite and Lumen require individual evaluation and may not be supported.

## Development roadmap

Work will be divided into stages:

1. Inspect and document the available original codebase.
2. Define the architecture and limitations of the Xbox environment.
3. Build a stable startup process and logging.
4. Integrate PE format and machine architecture detection into the launcher.
5. Investigate Steam functionality.
6. Implement library management and game installation, if technically feasible.
7. Research per-game mod-loader installation, starting with BepInEx.
8. Test representative games from each engine and executable architecture.
9. Improve compatibility, interface, and performance based on test results.

## Contributions and testing

Whenever possible, test reports should include:

- Xbox model and system version.
- SteamBox version.
- Game name and version.
- Engine and executable format (PE32 or PE32+).
- Machine architecture (x86, x64, ARM, or ARM64).
- Runtime (Mono, IL2CPP, or other .NET runtime).
- Mod loader and version, if applicable.
- Graphics API used.
- Complete logs and steps to reproduce the issue.

## Disclaimer

This is an independent, experimental project. It is not an official product of Valve, Steam, Microsoft, Xbox, or any of the listed engine developers. All trademarks and names belong to their respective owners.

## Credits

- Original project: LeeHinze.
- Updated and rebuilt repository: [Bluey683/SteamBox-Update](https://github.com/Bluey683/SteamBox-Update).

### Initial Xbox UWP compatibility audit

This pass makes conservative changes based on source inspection; it is not a substitute for compiling with the Xbox toolchain or running on a console.

- The CoreWindow skeleton now waits with `ProcessOneAndAllPending` instead of continuously polling, avoiding a busy loop while the app is idle.
- The KERNEL32 memory shims now reject executable page protections. The separate JIT probe still tests the platform API and must be treated as unavailable unless the Xbox runtime explicitly permits it.
- The virtual HWND registry now computes rectangle dimensions with 64-bit intermediates and rejects dimensions that cannot fit in a Win32 `LONG`.
- The x86 thunk metadata now records each argument's original x86 source location (stack, ECX, or EDX) as well as its destination Windows x64 location. This is still metadata only; no executable thunk is emitted.
- The package manifest targets `Windows.Xbox`, and the project is configured as a UWP x64 app.
- **Packaging issue found:** the project manifest item previously pointed one directory too high; the path is now corrected to the repository-root `Package.appxmanifest`. The three logo files referenced by that manifest (`Assets/StoreLogo.png`, `Assets/Square150x150Logo.png`, and `Assets/Square44x44Logo.png`) are currently absent, so packaging still cannot be considered complete. This does not establish that every imported Win32/WinRT API is allowed or that the package can be installed: package assets/signing and a real Xbox build remain outstanding.
- PE parsing/layout/import/relocation code is offline buffer processing; it does not grant permission to load or execute desktop PE images inside the UWP process.
- WinRT wrappers call host WinRT APIs and remain subject to available runtime classes, API contracts, COM ABI, and AppContainer capabilities.
- No claim of game, Steam client, BepInEx, arbitrary Win32 window, or x86 execution compatibility is made.


### RTSS-style FPS overlay\n\n- The D3D11 CoreWindow renderer draws a compact FPS panel in the top-left corner using Direct2D and DirectWrite.\n- FPS is measured from actual host presentation-loop frame timing with QueryPerformanceCounter and refreshed over a rolling half-second window. It is SteamBox renderer FPS, not the FPS of a separate game process unless that game is actually presenting through this renderer.\n- The D3D12 fallback currently has no text overlay; the panel is active on the D3D11 backend. Overlay placement and rendering must be validated on Xbox hardware.\n\n### Real CPU and GPU telemetry\n\n- `src/SteamBox.App/PerformanceMonitor.h/.cpp` samples actual SteamBox process CPU time with `GetProcessTimes`, normalized across the logical processor count. The first sample primes the counter; subsequent samples report a percentage.\n- GPU telemetry uses the hardware DXGI adapter and `IDXGIAdapter3::QueryVideoMemoryInfo` to report real local and non-local GPU memory usage and budget.\n- The app writes a one-second performance sample to the debugger output. These are measured host values, not simulated estimates.\n- **Important distinction:** DXGI video-memory usage is not GPU core/engine utilization. A supported Xbox UWP API for total GPU utilization is not established here, so SteamBox does not invent a GPU utilization percentage. GPU memory counters may also be unavailable on a given Xbox runtime/adapter.\n\n### Fullscreen window presentation

- `src/SteamBox.App/WindowPresentation.h/.cpp` computes source/destination rectangles for presenting virtual Win32 windows inside the app's single Xbox `CoreWindow`.
- Modes: `Fit` (preserve aspect ratio and letterbox/pillarbox), `Fill` (cover the screen and crop source edges), `Stretch` (fill the screen with possible distortion), and `IntegerFit` (integer scaling where possible).
- A normal-sized virtual window can therefore be presented across the full app surface instead of being displayed as a small desktop-style window.
- **Current scope: geometry only.** The helper does not create a swapchain, draw pixels, change the Xbox display mode, or connect to a renderer. The rendering backend must use the calculated rectangles and clear the unused bars for `Fit`. Fullscreen presentation is not yet end-to-end implemented or tested on Xbox.


### Direct3D 11 CoreWindow surface

- `src/SteamBox.App/CoreWindowRenderer.h/.cpp` creates a hardware D3D11 device and a DXGI flip-sequential swap chain with `CreateSwapChainForCoreWindow`.
- The app initializes the renderer for its existing UWP `CoreWindow`, resizes the swap-chain buffers on `SizeChanged`, clears the back buffer, and presents with vertical sync.
- The project links `d3d11.lib` and `dxgi.lib`.
- **Current scope:** this displays a full-CoreWindow background frame. It does not yet composite virtual HWND surfaces, transfer a game's framebuffer, implement DirectX translation, or prove that arbitrary PC games can render. Device creation and swap-chain support must be compiled and verified on the target Xbox/Dev Mode environment.


### D3D11 texture presentation path

- `CoreWindowRenderer::PresentTexture` accepts a caller-owned `ID3D11ShaderResourceView`, a source rectangle in texture pixels, and a destination rectangle in swap-chain pixels.
- A small D3D11 shader samples the supplied texture; the destination is rendered as a viewport and the remaining surface is cleared to the SteamBox background.
- The method validates source and destination bounds and releases the SRV binding after drawing.
- This is the host-side texture presentation interface. It does **not** create a game framebuffer, capture another process, translate DirectX/Vulkan/OpenGL, or provide a guest-to-host shared texture bridge. The game/runtime backend must supply a valid texture created on the same D3D11 device (or copy it through an explicitly supported interop path). Shader compilation and Xbox validation remain outstanding.


### Direct3D 12 CoreWindow backend (optional)

- `src/SteamBox.App/CoreWindowD3D12Renderer.h/.cpp` adds a separate D3D12 renderer alongside the existing D3D11 renderer.
- Creates a D3D12 device, direct command queue, two-buffer DXGI CoreWindow swap chain, RTV heap, command allocators/list, and fence-based frame synchronization.
- Handles CoreWindow resize by waiting for GPU work and rebuilding back-buffer views.
- The backend is currently an optional class and is **not selected by the app startup**; D3D11 remains the active renderer.
- **Current scope:** the D3D12 backend clears and presents a background surface only. It does not yet draw a supplied game texture, translate D3D11/D3D12 game commands, or run a game's D3D12 renderer. Availability of D3D12, CoreWindow swap-chain support, and the required synchronization APIs must be verified with an Xbox-targeted build and console test.


### Renderer initialization fallback

- App startup now attempts the D3D11 CoreWindow renderer first and falls back to the D3D12 CoreWindow renderer if D3D11 initialization fails.
- The selected backend receives resize and render calls; both backends are reset during app shutdown.
- Initialization outcomes are sent to the debugger with `OutputDebugStringW`.
- This is a fallback strategy, not proof that either backend is available on every Xbox OS build. If both fail, the app remains alive but has no working graphics surface; inspect the debugger output and HRESULTs from the renderer classes.


### Xbox shell and controller foundation

- The UWP app initializes its Xbox-local compatibility UserProfile asynchronously during app loading and applies `USERPROFILE`, `APPDATA`, `LOCALAPPDATA`, `TEMP`, and `TMP` to the SteamBox process environment.
- The D3D11 CoreWindow renderer now draws a basic TV-friendly SteamBox shell menu and the host FPS counter with Direct2D/DirectWrite.
- The first connected Xbox Gamepad can navigate the menu with D-pad Up/Down and select with A. Menu actions currently report their state to the debugger; the Library and Steam entries are explicitly placeholders.
- The optional D3D12 fallback still presents only its background surface. The shell menu is currently rendered by the D3D11 backend.
- Package logo assets can be generated with `tools/package/GenerateAssets.ps1`; see [BUILD.md](BUILD.md) for the current project build steps.

These additions improve the native app shell only. They do not launch Steam, enumerate a Steam library, install PC games, execute guest PE images, or provide a desktop Windows environment.


### Steam installed-games folder discovery

- SteamBox scans the app-local path `Steam/SteamClient/steamapps/common` under `ApplicationData::Current().LocalFolder()`.
- Each immediate subfolder is listed as a possible installed game. A bounded search (up to four nested directory levels) looks for an `.exe` and records its path for later compatibility checks.
- The scanner is read-only: it does not launch executables, install games, or access arbitrary external drives.
- The folder must be populated inside SteamBox's own writable package storage. This does not automatically discover a Steam installation elsewhere on the Xbox or grant access to another app's files.
- Results currently go to debugger logs; the interactive library UI and game-launch pipeline are not yet connected.

### Windows-style virtual mouse cursor

- The D3D11 CoreWindow shell now draws an arrow-shaped cursor over its interface.
- The left Xbox stick moves it with a dead zone, frame-time-based movement, and bounds clamping. **A** acts as the left-click/select action for the shell menu; the hovered menu row becomes the active selection.
- The pointer is rendered inside SteamBox only. It is not a system-wide Windows cursor and does not inject mouse input into other apps or processes; UWP/AppContainer does not grant that capability through this implementation.
- Right-click/context menus, wheel scrolling, text-entry pointer support, and game-level mouse input are not implemented yet. The D3D12 fallback currently has no cursor overlay.
- Requires a Windows/Xbox-targeted build and on-device testing; no successful build or Xbox validation is claimed.

