# BepInEx Integration Plan

## Status

Research and compatibility planning only. SteamBox does not currently bundle, install, inject, or launch BepInEx. Xbox compatibility has not been demonstrated.

## Purpose

BepInEx is a plugin/modding framework used by Unity games and some .NET-based games. SteamBox may offer per-game BepInEx setup after it can reliably identify the game's runtime and executable architecture.

Official project: https://github.com/BepInEx/BepInEx  
Official installation documentation: https://docs.bepinex.dev/master/articles/user_guide/installation/

## Runtime profiles to detect

Before offering installation, inspect the game directory and executable:

- **Unity Mono:** commonly has a `*_Data/Managed` directory. Select a BepInEx build matching the game's operating system and x86/x64 architecture.
- **Unity IL2CPP:** commonly has an `*_Data/il2cpp_data` directory. This requires the corresponding IL2CPP build and supporting native/runtime components.
- **Other .NET games:** identify the actual runtime and framework before considering the BepInEx .NET Framework build.

Directory names are hints, not proof. Detection should be confirmed with metadata and logs where possible.

## Planned SteamBox workflow

1. Scan the selected game's files without modifying them.
2. Identify the game engine/runtime, PE format, machine architecture, and required dependencies.
3. Show the detected profile and whether a matching BepInEx distribution is available.
4. Ask the user before downloading or changing game files.
5. Download only official BepInEx releases/builds and verify the archive before extraction.
6. Back up files that would be changed.
7. Install into the selected game's directory only when the runtime profile is supported.
8. Launch through the normal game-launch path and capture BepInEx logs.
9. Provide a restore/uninstall action that removes only files SteamBox installed and restores backups.

## Xbox-specific constraints

- BepInEx documentation describes Windows, Linux, and macOS environments; this does not establish support for Xbox UWP or Xbox Dev Mode.
- BepInEx commonly relies on native loader/injection mechanisms, runtime hooks, Harmony patching, and game-directory file access. Xbox package restrictions may block these mechanisms.
- The SteamBox package being x64 does not make x86 BepInEx builds executable.
- PE32/PE32+ detection is only one compatibility check. Native dependencies, Mono/.NET runtime availability, filesystem permissions, process creation, and the game's graphics/runtime requirements must also be validated.
- BepInEx upstream identifies Unity Mono as its stable release target; IL2CPP support uses separate builds and must be evaluated independently. See the official installation guide and upstream compatibility information.

## Acceptance tests

- Detect a known Unity Mono x86 game and correctly identify its PE architecture.
- Detect a known Unity Mono x64 game and correctly identify its PE architecture.
- Detect a known Unity IL2CPP game without incorrectly treating it as Mono.
- Refuse installation when no matching build or required runtime is available.
- Preserve original game files and support clean rollback.
- Capture loader logs and report the exact failure stage.
- Run each test on the actual Xbox Dev Mode target; desktop success is not Xbox validation.

## References

- BepInEx project: https://github.com/BepInEx/BepInEx
- Installation guide: https://docs.bepinex.dev/master/articles/user_guide/installation/
- Unity Mono guide: https://docs.bepinex.dev/master/articles/user_guide/installation/unity_mono.html
- Unity IL2CPP guide: https://docs.bepinex.dev/master/articles/user_guide/installation/unity_il2cpp.html
