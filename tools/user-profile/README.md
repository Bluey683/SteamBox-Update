# Xbox UserProfile Runtime Helper

This helper creates one Windows-style compatibility profile for the **entire SteamBox runtime** on Xbox. It is not a Steam account profile and is not a Windows Desktop user account.

The profile is shared by compatible apps, Steam, games launched through or outside Steam, engines, launchers, and mod loaders running inside SteamBox.

## Xbox storage implementation

The Xbox/UWP entry point obtains the package's private writable storage directory through:

\`ApplicationData::Current().LocalFolder()\`

It then creates the profile using the UWP Windows.Storage APIs. No drive letter or desktop Windows user directory is hard-coded.

Example usage from a C++/WinRT coroutine:

```cpp
#include "UserProfile.h"

steambox::profile::UserProfilePaths profile;
std::wstring profileError;
co_await steambox::profile::CreateXboxUserProfileAsync(profile, profileError);
if (!profileError.empty()) {
    // Log profileError and stop the launch operation.
    co_return;
}

std::wstring environmentError;
if (!steambox::profile::ApplyProcessEnvironment(
        profile, environmentError)) {
    // Log the environment setup failure.
    co_return;
}

// Continue with the SteamBox app/game launch flow.
```

The app's coroutine must run in a correctly initialized C++/WinRT environment. The Xbox app should call this during runtime initialization, before launching apps or games.

## Directory layout

```text
LocalFolder/
└── UserProfile/
    └── Default/
        ├── AppData/
        │   ├── Local/
        │   │   └── Temp/
        │   ├── LocalLow/
        │   └── Roaming/
        ├── Desktop/
        ├── Documents/
        ├── Downloads/
        ├── Saved Games/
        ├── Pictures/
        ├── Music/
        └── Videos/
```

## Environment variables

The helper sets these variables for the current process: USERPROFILE, APPDATA, LOCALAPPDATA, TEMP, and TMP. Processes launched normally by that process generally inherit its environment.

This does not create a real Windows account, grant access to protected locations, or guarantee that every child process can be launched on Xbox.

## Build integration

The source uses C++/WinRT headers from the Windows SDK and C++20 coroutine support. Add this directory to the Xbox app's native project and ensure the app links the Windows Runtime libraries required by its UWP project.

```sh
cmake -S tools/user-profile -B build/user-profile
cmake --build build/user-profile --config Release
```

A standalone build requires a Windows SDK and a C++/WinRT-capable toolchain for the Xbox-specific entry point.

## Limitations

- This helper is not yet connected to SteamBox's actual app/game launcher.
- Environment variables are not equivalent to Known Folder API redirection.
- It does not intercept arbitrary file APIs or translate every hard-coded Windows path.
- Xbox UWP/Dev Mode process, filesystem, and capability restrictions still apply.
- Compatibility must be verified on the target Xbox with each runtime/game type.
- The helper does not copy, move, or delete existing user data.
