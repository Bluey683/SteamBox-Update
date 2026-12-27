# SteamBox-Update

A rebuild and update of the Steam Box project for Xbox, originally associated with LeeHinze.

> **Status: planning and reconstruction.** The items described in this README are project goals; they do not mean that features are already implemented or that all games will work.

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

### Game engines and technologies

Compatibility will be evaluated on a per-game basis, considering the game version, architecture, dependencies, and graphics APIs — not just the engine name.

**3D**
- Unreal Engine 3, 4, and 5
- Unity
- Godot
- CryEngine
- Open 3D Engine (O3DE)
- Source Engine
- id Tech

**2D and cross-platform**
- GameMaker
- RPG Maker
- Construct
- Defold
- Cocos2d-x
- MonoGame
- SDL

These engines are research targets, not a promise of universal compatibility.

## Planned features

- TV-friendly interface and navigation with an Xbox controller.
- Controller, keyboard, and mouse support when available.
- Game library and management.
- Storage and file management.
- Logs and diagnostic reports.
- Game architecture and dependency detection.
- Compatibility testing per game and graphics API.

## Compatibility and limitations

The Xbox environment has its own restrictions on execution, permissions, memory, storage, and API access. Traditional Windows games may depend on services, drivers, anti-cheat systems, launchers, or operating system features that are unavailable in this environment.

DirectX 9, DirectX 11, DirectX 12, Vulkan, and OpenGL will be evaluated according to what the environment actually allows. Having an API or translation layer available does not guarantee that a game will work.

Advanced Unreal Engine 5 features such as Nanite and Lumen require individual evaluation and may not be supported.

## Development roadmap

Work will be divided into stages:

1. Inspect and document the available original codebase.
2. Define the architecture and limitations of the Xbox environment.
3. Build a stable startup process and logging.
4. Investigate Steam functionality.
5. Implement library management and game installation, if technically feasible.
6. Test representative games from each engine.
7. Improve compatibility, interface, and performance based on test results.

## Contributions and testing

Whenever possible, test reports should include:

- Xbox model and system version.
- SteamBox version.
- Game name and version.
- Engine and architecture (x86 or x64).
- Graphics API used.
- Complete logs and steps to reproduce the issue.

## Disclaimer

This is an independent, experimental project. It is not an official product of Valve, Steam, Microsoft, Xbox, or any of the listed engine developers. All trademarks and names belong to their respective owners.

## Credits

- Original project: LeeHinze.
- Updated and rebuilt repository: [Bluey683/SteamBox-Update](https://github.com/Bluey683/SteamBox-Update).
