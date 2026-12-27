# User Profiles

## Status

User profile support is a planned SteamBox feature. The repository does not yet contain a launcher UI or a profile-management implementation.

## Purpose

A SteamBox user profile keeps launcher preferences and per-user game-management data together. Profiles are local to the SteamBox package unless a future, explicitly designed sync feature is added.

## Planned profile data

Each profile may contain:

- A unique internal ID.
- Display name and optional avatar.
- Interface language and accessibility preferences.
- Controller, keyboard, and mouse preferences.
- Per-game launch options and compatibility notes.
- Per-game mod-loader settings, including BepInEx state where supported.
- Library presentation preferences and recently played entries.

Save-game files should remain under each game's own save-data location unless a game-specific backup feature is explicitly enabled. The profile should store references and metadata rather than silently moving or duplicating saves.

## Example profile document

This is an illustrative data shape, not an implemented or finalized API:

```json
{
  "schemaVersion": 1,
  "profileId": "local-default",
  "displayName": "Player",
  "avatar": null,
  "preferences": {
    "language": "en-US",
    "controllerEnabled": true
  },
  "games": {
    "example-game-id": {
      "launchOptions": "",
      "compatibilityProfile": "default",
      "modLoader": {
        "name": "BepInEx",
        "enabled": false
      }
    }
  }
}
```

## Planned behavior

1. Create a default profile on first launch.
2. Allow the user to create, rename, select, and delete local profiles.
3. Confirm before deleting a profile and explain whether associated settings or backups will be removed.
4. Keep each profile's preferences isolated.
5. Validate profile data and handle unknown schema versions safely.
6. Write changes atomically and keep a recoverable backup.
7. Never store Steam passwords, authentication tokens, or other credentials in the profile.
8. Do not claim that profile switching changes the signed-in Xbox or Steam account. Those identities are managed separately by their respective platforms.

## Xbox storage and security

- Store profile data in the app's permitted per-user package storage, such as LocalState.
- Do not assume access to another Xbox user's data or to arbitrary locations outside the package sandbox.
- Treat imported profile files as untrusted input; validate lengths, types, paths, and schema versions.
- Do not allow profile fields to construct arbitrary filesystem paths without normalization and containment checks.
- Backups and exports should require an explicit user action.

## Acceptance tests

- First launch creates one valid default profile.
- Multiple profiles retain separate preferences.
- Switching profiles does not expose another profile's settings.
- Rename, delete, and cancellation flows behave correctly.
- Corrupt or unsupported profile files fail safely and do not overwrite the last valid profile.
- Profile data survives app restart and package updates where Xbox storage rules permit.
- No Steam or Xbox credentials are written to profile files.

## Implementation boundary

Profile management is independent of Steam sign-in and Xbox account management. It should be integrated into the launcher only after the Xbox app shell and its permitted storage behavior are established.
