# SteamBox Xbox UWP Build Guide

## Current state

SteamBox-Update contains a native C++/WinRT UWP x64 application project at
`src/SteamBox.App/SteamBox.App.vcxproj`. It uses `IFrameworkView` and
`CoreWindow`; it does not use XAML, WinUI, WPF, or a Windows Desktop target.

The repository is still an experimental prototype. A successful compile has not
yet been confirmed in this project session, and Xbox installation/runtime
validation has not been completed. Steam client startup, PC game execution,
x86 translation, and mod-loader execution are not working features yet.

## Required development environment

- Windows 10/11 development PC.
- Visual Studio 2022 with **Desktop development with C++** and **Universal Windows Platform development** workloads.
- MSVC v143 toolset.
- Windows 10/11 SDK version 10.0.26100.0 (the version currently selected by the project).
- Xbox Dev Mode console for deployment and runtime testing.

## Prepare package assets

The app manifest references three PNG logo files. Generate them before building:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/package/GenerateAssets.ps1
```

The script creates `Assets/StoreLogo.png`, `Assets/Square150x150Logo.png`,
and `Assets/Square44x44Logo.png`.

## Compile the UWP application

From the repository root, run:

```powershell
msbuild src/SteamBox.App/SteamBox.App.vcxproj /m /p:Configuration=Release /p:Platform=x64
```

For a Debug build:

```powershell
msbuild src/SteamBox.App/SteamBox.App.vcxproj /m /p:Configuration=Debug /p:Platform=x64
```

These commands request compilation of the application project. They do not
guarantee that an installable APPX/MSIX package will be produced.

## Xbox deployment status

Package signing, certificate installation, final package generation, and
deployment instructions still need to be validated with the Xbox Dev Mode
workflow. The manifest publisher must match the certificate used to sign the
package. Do not change the publisher or install an untrusted certificate without
checking the package identity.

## Current prototype features

- Native C++/WinRT `IFrameworkView` / `CoreWindow` app shell.
- D3D11 CoreWindow renderer with optional D3D12 background-renderer fallback.
- D3D11 shell menu and FPS overlay using Direct2D/DirectWrite.
- Xbox Gamepad D-pad navigation and A-button selection for shell placeholders.
- Xbox-local UserProfile directory creation and process environment variables.
- Host process CPU and DXGI GPU-memory diagnostics.
- PE32/PE32+ inspection and early compatibility-planning helpers.

The menu is a shell prototype. Library and Steam entries are placeholders, not
working launchers. The D3D12 fallback currently does not draw the shell menu.

## Validation checklist

1. Build Debug and Release x64 with the selected SDK.
2. Confirm all manifest assets are generated and included.
3. Complete package signing and install the package in Xbox Dev Mode.
4. Confirm CoreWindow creation and D3D11 rendering.
5. Test D-pad/A-button navigation with a physical Xbox controller.
6. Confirm UserProfile folders are created under package LocalState.
7. Collect debugger output for CPU/GPU counters and graphics initialization.
8. Record Xbox OS version and any HRESULT/Win32 errors.

A successful application build does not prove Steam or arbitrary Windows PC
games can run in the Xbox UWP environment.
