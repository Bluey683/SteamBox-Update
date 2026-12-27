# Windows-Compatible User Profile

## Status

Initial Xbox/UWP directory-creation and process-environment helper implemented in `tools/user-profile`. It uses `ApplicationData::Current().LocalFolder()` and `Windows.Storage` to create the profile inside package-writable storage. It is not yet integrated into the SteamBox launcher, and full Known Folder/path translation is not implemented.

## Purpose

SteamBox needs a Windows-style per-user directory tree so compatible games and tools can find the locations they normally expect on Windows. This is not a player/account selector and does not create a real Windows or Xbox OS account.

## Proposed directory layout

The profile root will live inside SteamBox's permitted package storage, for example:

```text
UserProfile/
└── Default/
    ├── AppData/
    │   ├── Local/
    │   ├── LocalLow/
    │   └── Roaming/
    ├── Desktop/
    ├── Documents/
    ├── Downloads/
    ├── Favorites/
    ├── Links/
    ├── Music/
    ├── Pictures/
    ├── Saved Games/
    ├── Searches/
    └── Videos/
```

The Xbox helper resolves the physical root at runtime from the package's LocalFolder. The tree must not be created in a hard-coded drive or assumed Windows account directory.

## Windows path compatibility

For each launched game, SteamBox should provide a consistent virtual user profile:

- Set compatible environment variables such as `USERPROFILE`, `APPDATA`, and `LOCALAPPDATA` to the mapped profile locations when the launch environment supports doing so.
- Map common Windows known-folder paths (Documents, Saved Games, Desktop, Downloads, Pictures, Music, and Videos) to the corresponding directories under this profile.
- Preserve expected separation between `AppData\Local`, `AppData\LocalLow`, and `AppData\Roaming`.
- Normalize path separators and handle case-insensitive Windows-style path comparisons where the compatibility layer controls file access.
- Create required directories before launch and report filesystem/path errors in the log.
- Keep each game's data in its expected location; do not silently redirect every save or configuration file into one shared folder.

A complete solution may require a filesystem/path translation layer or compatible implementations of Windows known-folder APIs. Setting environment variables alone is not sufficient for every game.

## Xbox/UWP constraints

- The physical profile must remain inside storage the SteamBox package is allowed to access, such as its writable app data area.
- This is a compatibility profile, not access to the Xbox system's real Windows user profile.
- Xbox UWP/Dev Mode may restrict process creation, environment configuration, filesystem APIs, DLL loading, and access to known folders. Each mechanism must be tested on the actual target.
- Do not claim that arbitrary desktop Win32 games can access these paths just because the directories exist.
- Never assume that SteamBox can read or write the real Xbox user's Desktop, Documents, or AppData.

## Current implementation\n\nThe helper creates Local, LocalLow, Roaming, Temp, Desktop, Documents, Downloads, Saved Games, Pictures, Music, and Videos. It sets `USERPROFILE`, `APPDATA`, `LOCALAPPDATA`, `TEMP`, and `TMP` for the current process. See [tools/user-profile](../tools/user-profile/README.md) for the Xbox C++/WinRT API and usage.\n\nThis is only the initial runtime helper: it does not yet redirect Known Folder APIs, translate arbitrary hard-coded paths, or integrate with the game launcher.\n\n## Example environment mapping

Illustrative only; actual paths must be obtained from the package at runtime:

| Windows variable / folder | Profile destination |
|---|---|
| `USERPROFILE` | `UserProfile\Default` |
| `APPDATA` | `UserProfile\Default\AppData\Roaming` |
| `LOCALAPPDATA` | `UserProfile\Default\AppData\Local` |
| `Documents` | `UserProfile\Default\Documents` |
| `Saved Games` | `UserProfile\Default\Saved Games` |
| `Desktop` | `UserProfile\Default\Desktop` |
| `Downloads` | `UserProfile\Default\Downloads` |

## Acceptance tests

- First launch creates the directory tree in package-writable storage.
- All configured environment variables resolve to existing directories.
- Games writing to Local, LocalLow, Roaming, Documents, and Saved Games do not collide.
- Paths containing spaces and non-ASCII characters work.
- Restarting SteamBox preserves profile files.
- A game cannot escape the profile/package storage through path traversal.
- Unsupported Windows APIs or inaccessible known folders produce clear diagnostics rather than false success.
- Tests are repeated on Xbox Dev Mode; desktop Windows tests alone do not establish Xbox compatibility.

## Security and data handling

- Treat game-generated files as untrusted data.
- Normalize and validate paths before creating, reading, or deleting files.
- Do not store Steam passwords, authentication tokens, or Xbox credentials in this directory.
- Do not delete user data during cleanup or uninstall without an explicit confirmation and clear scope.

## References

- Microsoft UWP app data: https://learn.microsoft.com/windows/uwp/app-settings/store-and-retrieve-app-data
- Microsoft Known Folders: https://learn.microsoft.com/windows/win32/shell/known-folders
