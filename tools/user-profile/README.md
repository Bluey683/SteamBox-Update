# UserProfile Runtime Helper

This directory contains the first C++ implementation of SteamBox's Windows-style user profile directory helper.

## Build

From the repository root:

```sh
cmake -S tools/user-profile -B build/user-profile
cmake --build build/user-profile --config Release
```

The output is a static library named `steambox_user_profile`.

## Integrate with the Xbox app

The app must obtain its own writable package data directory using the supported UWP/Xbox storage API, then pass that path to the helper:

```cpp
steambox::profile::UserProfilePaths profile;
std::wstring error;

if (!steambox::profile::CreateUserProfile(packageWritableRoot, profile, error)) {
    // Log the error and do not launch the game.
}

if (!steambox::profile::ApplyProcessEnvironment(profile, error)) {
    // Log that environment mapping is unavailable.
}
```

`packageWritableRoot` is intentionally supplied by the app. Do not hard-code a drive letter or assume access to a desktop Windows user directory.

## What this implementation does

- Creates `AppData/Local`, `AppData/LocalLow`, and `AppData/Roaming`.
- Creates Desktop, Documents, Downloads, Saved Games, Pictures, Music, and Videos.
- Sets `USERPROFILE`, `APPDATA`, and `LOCALAPPDATA` in the current process on Windows.
- Sets `HOMEDRIVE` and `HOMEPATH` when the package storage path has a drive root.
- Returns errors instead of silently claiming success.

## Important limitations

- The helper is not yet connected to SteamBox's app startup or game launcher.
- Environment variables affect the current process and normally its subsequently launched child processes; they do not redirect Windows Known Folder APIs.
- Full Known Folder redirection and filesystem path translation require additional compatibility work.
- Xbox UWP/Dev Mode restrictions may prevent launching arbitrary Win32 child processes or applying all expected environment behavior. Test on the actual Xbox target.
- The helper does not copy, move, or delete existing user data.
